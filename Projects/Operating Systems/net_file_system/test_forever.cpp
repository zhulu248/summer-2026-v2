// test_expose_bugs.cpp
// Valid, border-of-correctness requests that tend to expose:
//  - pathname/filename/username off-by-one bugs
//  - directory “shrink when a direntry block becomes empty” bugs
//  - servers that accidentally treat file data as C-strings (embedded '\0' bytes)
//
// Compile (macOS example):
//   clang++ -D_XOPEN_SOURCE -I/usr/local/opt/boost/include -g -Wall -std=c++20 \
//     -Wno-deprecated-declarations -o test_expose_bugs test_expose_bugs.cpp libfs_client_macos.o \
//     -L/usr/local/opt/boost/lib -lboost_thread
//
// Run:
//   ./test_expose_bugs localhost <port>

#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <iostream>

#include "fs_client.h"
#include "fs_param.h"
#include "fs_server.h"

static std::string repeat_char(char c, int n) {
    return std::string(std::max(0, n), c);
}

static std::string make_segment(int idx, int len) {
    char c = char('a' + (idx % 26));
    return std::string(len, c);
}

// Build a pathname whose length is EXACTLY FS_MAXPATHNAME (and does not end with '/'),
// composed of segments each <= FS_MAXFILENAME.
// Returns segments (each segment is a directory name).
static std::vector<std::string> make_max_path_segments() {
    std::vector<std::string> segs;

    int remaining = FS_MAXPATHNAME; // total allowed length of pathname string
    int idx = 0;

    // Each segment contributes: "/" + seg
    while (remaining > 1 + FS_MAXFILENAME) {
        segs.push_back(make_segment(idx++, FS_MAXFILENAME));
        remaining -= (1 + FS_MAXFILENAME);
    }

    // Now remaining <= 1 + FS_MAXFILENAME
    // We need last segment length = remaining - 1 (because of the leading '/')
    int last_len = remaining - 1;

    // If last_len == 0, we would end with a trailing '/', which is invalid.
    // Fix by shortening the previous segment by 1 and making the last segment length 1.
    if (last_len == 0) {
        assert(!segs.empty());
        assert((int)segs.back().size() >= 2);
        segs.back().pop_back();
        last_len = 1;
    }

    assert(last_len >= 1 && last_len <= FS_MAXFILENAME);
    segs.push_back(make_segment(idx++, last_len));

    // Sanity check length
    int total = 0;
    for (auto &s : segs) total += 1 + (int)s.size();
    assert(total == FS_MAXPATHNAME);

    return segs;
}

static std::string join_path_prefix(const std::vector<std::string>& segs, int upto_inclusive) {
    std::string p;
    for (int i = 0; i <= upto_inclusive; i++) {
        p.push_back('/');
        p += segs[i];
    }
    return p;
}

// Make a filename of EXACTLY FS_MAXFILENAME characters, unique per i.
static std::string make_max_filename(int i) {
    std::string suffix = std::to_string(i);
    // Reserve last chars for suffix (ensure at least 1 char prefix).
    int prefix_len = std::max(1, (int)FS_MAXFILENAME - (int)suffix.size());
    std::string name = std::string(prefix_len, 'f');
    // If name is longer than needed, trim.
    if ((int)name.size() > FS_MAXFILENAME - (int)suffix.size())
        name.resize(FS_MAXFILENAME - (int)suffix.size());
    name += suffix;
    // Pad/truncate to exactly FS_MAXFILENAME
    if ((int)name.size() < FS_MAXFILENAME) name += std::string(FS_MAXFILENAME - (int)name.size(), 'x');
    if ((int)name.size() > FS_MAXFILENAME) name.resize(FS_MAXFILENAME);
    assert((int)name.size() == FS_MAXFILENAME);
    return name;
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: " << argv[0] << " <server> <port>\n";
        return 2;
    }
    const char* server = argv[1];
    int port = std::atoi(argv[2]);

    int st = fs_clientinit(server, port);
    assert(st == 0);

    // Borderline username: exactly FS_MAXUSERNAME chars (no whitespace).
    std::string user = std::string(FS_MAXUSERNAME, 'u');
    assert((int)user.size() == FS_MAXUSERNAME);

    // Borderline pathname: exactly FS_MAXPATHNAME chars.
    std::vector<std::string> segs = make_max_path_segments();

    // 1) Create a deep directory chain up to the max pathname.
    for (int i = 0; i < (int)segs.size(); i++) {
        std::string dirpath = join_path_prefix(segs, i);
        st = fs_create(user.c_str(), dirpath.c_str(), 'd');
        assert(st == 0);
    }

    std::string baseDir = join_path_prefix(segs, (int)segs.size() - 1);

    // 2) Create enough files to force at least TWO direntry blocks:
    //    FS_DIRENTRIES fills first block, +1 forces a second block.
    const int N = FS_DIRENTRIES + 1;

    std::vector<std::string> files;
    files.reserve(N);

    for (int i = 0; i < N; i++) {
        std::string fname = make_max_filename(i);
        std::string fpath = baseDir + "/" + fname;
        st = fs_create(user.c_str(), fpath.c_str(), 'f');
        assert(st == 0);
        files.push_back(fpath);
    }

    // 3) Write binary data (includes many '\0' bytes) to the LAST file.
    std::array<char, FS_BLOCKSIZE> data{};
    for (int i = 0; i < FS_BLOCKSIZE; i++) {
        data[i] = static_cast<char>(i & 0xFF); // 0,1,2,... includes '\0'
    }

    st = fs_writeblock(user.c_str(), files.back().c_str(), 0, data.data());
    assert(st == 0);

    std::array<char, FS_BLOCKSIZE> out{};
    st = fs_readblock(user.c_str(), files.back().c_str(), 0, out.data());
    assert(st == 0);
    assert(std::memcmp(data.data(), out.data(), FS_BLOCKSIZE) == 0);

    // 4) Delete ALL files in the FIRST direntry block.
    //    After the last deletion here, the first direntry block becomes empty.
    //    Correct server must SHRINK the directory (remove that empty block and shift).
    for (int i = 0; i < FS_DIRENTRIES; i++) {
        st = fs_delete(user.c_str(), files[i].c_str());
        assert(st == 0);
    }

    // 5) The remaining file (the one that was in the second block) must still be accessible.
    st = fs_readblock(user.c_str(), files.back().c_str(), 0, out.data());
    assert(st == 0);
    assert(std::memcmp(data.data(), out.data(), FS_BLOCKSIZE) == 0);

    // 6) Cleanup: delete remaining file(s), then delete the directory chain bottom-up.
    for (int i = FS_DIRENTRIES; i < N; i++) {
        st = fs_delete(user.c_str(), files[i].c_str());
        assert(st == 0);
    }

    // Delete directories in reverse order (must be empty).
    for (int i = (int)segs.size() - 1; i >= 0; i--) {
        std::string dirpath = join_path_prefix(segs, i);
        st = fs_delete(user.c_str(), dirpath.c_str());
        assert(st == 0);
    }

    return 0;
}