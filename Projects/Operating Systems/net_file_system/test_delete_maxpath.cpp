#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

#include "fs_client.h"
#include "fs_param.h"
#include "fs_server.h"

static std::string seg(char c, int len) {
    return std::string(std::max(0, len), c);
}

// Build segments so that the full pathname length is exactly FS_MAXPATHNAME,
// with each segment length <= FS_MAXFILENAME and pathname does not end with '/'.
static std::vector<std::string> make_segments_exact_maxpath() {
    std::vector<std::string> segs;
    int remaining = (int)FS_MAXPATHNAME;

    int idx = 0;
    while (remaining > 1 + (int)FS_MAXFILENAME) {
        segs.push_back(seg(char('a' + (idx++ % 26)), (int)FS_MAXFILENAME));
        remaining -= (1 + (int)FS_MAXFILENAME);
    }

    int last_len = remaining - 1; // account for leading '/'
    if (last_len == 0) {
        // Avoid trailing '/', adjust previous segment by -1 and make last_len=1
        assert(!segs.empty());
        assert((int)segs.back().size() >= 2);
        segs.back().pop_back();
        last_len = 1;
    }

    assert(1 <= last_len && last_len <= (int)FS_MAXFILENAME);
    segs.push_back(seg(char('a' + (idx++ % 26)), last_len));

    // sanity: compute total length
    int total = 0;
    for (auto& s : segs) total += 1 + (int)s.size();
    assert(total == (int)FS_MAXPATHNAME);

    return segs;
}

static std::string prefix_path(const std::vector<std::string>& segs, int i) {
    std::string p;
    for (int k = 0; k <= i; k++) {
        p.push_back('/');
        p += segs[k];
    }
    return p;
}

static void CHECK(int st, const char* what, const std::string& path) {
    if (st != 0) {
        std::cerr << "FAIL: " << what << " st=" << st
                  << " path_len=" << path.size()
                  << " max=" << FS_MAXPATHNAME
                  << "\nPATH=\"" << path << "\"\n";
        std::exit(1);
    }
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

    std::string user((int)FS_MAXUSERNAME, 'u'); // exactly max username
    assert((int)user.size() == (int)FS_MAXUSERNAME);

    auto segs = make_segments_exact_maxpath();

    // Create directory chain down to the max-length path
    for (int i = 0; i < (int)segs.size(); i++) {
        std::string p = prefix_path(segs, i);
        st = fs_create(user.c_str(), p.c_str(), 'd');
        CHECK(st, "fs_create dir", p);
    }

    // Delete the deepest directory (pathname length exactly FS_MAXPATHNAME)
    std::string deepest = prefix_path(segs, (int)segs.size() - 1);
    assert((int)deepest.size() == (int)FS_MAXPATHNAME);

    st = fs_delete(user.c_str(), deepest.c_str());
    CHECK(st, "fs_delete deepest", deepest);

    // Cleanup: delete remaining dirs bottom-up
    for (int i = (int)segs.size() - 2; i >= 0; i--) {
        std::string p = prefix_path(segs, i);
        st = fs_delete(user.c_str(), p.c_str());
        CHECK(st, "fs_delete parent", p);
    }

    std::cout << "PASS\n";
    return 0;
}