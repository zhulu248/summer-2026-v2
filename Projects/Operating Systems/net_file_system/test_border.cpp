// test_border_valid.cpp
// Valid, “borderline-correct” requests only (per spec).
// Stresses parsing/validation edges using ONLY:
//   fs_create, fs_writeblock, fs_readblock, fs_delete
//
// What it tests (all VALID):
//  1) Username length == FS_MAXUSERNAME
//  2) Pathname length == FS_MAXPATHNAME (exact), filename length == FS_MAXFILENAME
//  3) Writing blocks sequentially up to block index FS_MAXFILEBLOCKS-1 (file reaches max size)
//  4) Directory growth across a direntry-block boundary (FS_DIRENTRIES+1 files)
//  5) Reuse of lowest-numbered unused direntry after delete (create after delete)

#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include <iostream>
#include "fs_client.h"
#include "fs_param.h"
#include "fs_server.h"

static std::string repeat_char(char c, size_t n) {
    return std::string(n, c);
}

static std::string join_path(const std::vector<std::string>& segments_including_file) {
    std::string p = "/";
    for (size_t i = 0; i < segments_including_file.size(); i++) {
        if (i) p.push_back('/');
        p += segments_including_file[i];
    }
    return p;
}

// Build a valid pathname whose total length is exactly FS_MAXPATHNAME,
// and whose final component length is exactly FS_MAXFILENAME.
static std::vector<std::string> build_max_path_segments() {
    const int target = FS_MAXPATHNAME;
    const int file_len = FS_MAXFILENAME;

    // Total length = 1 (leading '/') + file_len + sum(dirLens) + m (slashes between segments),
    // where m = number of directory segments (>= 1).
    const int budget = target - 1 - file_len; // must equal sum(dirLens) + m
    assert(budget >= 2);                      // need at least one dir segment of length >=1 and one slash

    // Find smallest m such that we can pick dir lengths (1..FS_MAXFILENAME) satisfying sum(dirLens)+m = budget.
    int m = 1;
    while (true) {
        // min: sum(dirLens)=m (all ones) => sum+m = 2m
        // max: sum(dirLens)=m*FS_MAXFILENAME => sum+m = m*(FS_MAXFILENAME+1)
        if (2 * m <= budget && budget <= m * (FS_MAXFILENAME + 1)) break;
        m++;
    }

    int sum_needed = budget - m;              // sum(dirLens)
    int extra = sum_needed - m;               // extra beyond all-ones
    assert(extra >= 0);

    std::vector<int> dirLens(m, 1);
    for (int i = 0; i < m && extra > 0; i++) {
        int add = std::min(extra, (int)FS_MAXFILENAME - 1);
        dirLens[i] += add;
        extra -= add;
    }
    assert(extra == 0);

    std::vector<std::string> segments;
    segments.reserve((size_t)m + 1);

    // Directory segments: use only 'd' characters (valid filename chars, no whitespace, no '/').
    for (int i = 0; i < m; i++) {
        segments.push_back(repeat_char('d', (size_t)dirLens[i]));
    }

    // Final file segment: max filename length
    segments.push_back(repeat_char('f', (size_t)FS_MAXFILENAME));
    return segments;
}

static void fill_block(char* buf, unsigned idx) {
    // Valid block contents can be arbitrary bytes; keep it newline-free to avoid messy @@@ output.
    std::memset(buf, 'A' + (idx % 26), FS_BLOCKSIZE);
    buf[0] = '\0';
    buf[7] = '\0';
    buf[FS_BLOCKSIZE - 1] = '\0';
    buf[123 % FS_BLOCKSIZE] = '\0';
    // no '\n' or '\r'
}

int main(int argc, char* argv[]) {
    if (argc != 3) return 1;

    fs_clientinit(argv[1], std::atoi(argv[2]));

    // 1) Max-length valid username
    std::string user(FS_MAXUSERNAME, 'u');
    assert(!user.empty());

    // 2) Create a directory/file with pathname length exactly FS_MAXPATHNAME (valid)
    std::vector<std::string> segments = build_max_path_segments();
    std::string full_file_path = join_path(segments);
    assert((int)full_file_path.size() == FS_MAXPATHNAME);
    assert(full_file_path.front() == '/');
    assert(full_file_path.back() != '/');

    // Create directories along the path (all valid)
    std::vector<std::string> dir_segments(segments.begin(), segments.end() - 1);
    std::vector<std::string> prefix;
    prefix.reserve(dir_segments.size());

    for (size_t i = 0; i < dir_segments.size(); i++) {
        prefix.push_back(dir_segments[i]);
        std::string dir_path = join_path(prefix);
        int st = fs_create(user.c_str(), dir_path.c_str(), 'd');
        assert(st == 0);
    }

    // Create the file at the max-length pathname (valid)
    {
        int st = fs_create(user.c_str(), full_file_path.c_str(), 'f');
        assert(st == 0);
    }

    // 3) Write sequentially until the file reaches exactly FS_MAXFILEBLOCKS blocks (valid border)
    // The last valid write is block == FS_MAXFILEBLOCKS-1 (when current size is that index).
    char wbuf[FS_BLOCKSIZE];
    for (int b = 0; b < (int)FS_MAXFILEBLOCKS; b++) {
        fill_block(wbuf, (unsigned)b);
        int st = fs_writeblock(user.c_str(), full_file_path.c_str(), b, wbuf);
        assert(st == 0);
    }

    // Read back the last block (valid) and verify content matches what we wrote.
    char rbuf[FS_BLOCKSIZE];
    std::memset(rbuf, 0, sizeof(rbuf));
    {
        int last = (int)FS_MAXFILEBLOCKS - 1;
        int st = fs_readblock(user.c_str(), full_file_path.c_str(), last, rbuf);
        assert(st == 0);

        char expected[FS_BLOCKSIZE];
        fill_block(expected, (unsigned)last);
        assert(std::memcmp(expected, rbuf, FS_BLOCKSIZE) == 0);
    }

    // 4) Directory growth across one fs_direntry block boundary (valid)
    // Create a directory /direntries with max-length username (valid).
    {
        int st = fs_create(user.c_str(), "/direntries", 'd');
        assert(st == 0);
    }

    // Create FS_DIRENTRIES+1 files in /direntries to force allocation of a second direntry-data block.
    // Names are short and valid (no whitespace, no '/').
    std::vector<std::string> created;
    created.reserve((size_t)FS_DIRENTRIES + 1);

    for (int i = 0; i < (int)FS_DIRENTRIES + 1; i++) {
        std::string name = "x" + std::to_string(i); // e.g., x0, x1, ...
        std::string path = "/direntries/" + name;
        int st = fs_create(user.c_str(), path.c_str(), 'f');
        assert(st == 0);
        created.push_back(path);
    }

    // 5) Delete one early entry, then create a new file so the server must reuse the lowest-numbered unused direntry.
    {
        int st = fs_delete(user.c_str(), created[0].c_str());
        assert(st == 0);
    }
    {
        int st = fs_create(user.c_str(), "/direntries/reuse", 'f');
        assert(st == 0);
    }

    return 0;
}