#include <cassert>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "fs_client.h"
#include "fs_param.h"
#include "fs_server.h"

// Build a pathname of exactly FS_MAXPATHNAME chars (not counting the terminating '\0').
// Each component length <= FS_MAXFILENAME and >= 1.
static std::string make_max_path() {
    const int maxPath = (int)FS_MAXPATHNAME;
    const int maxName = (int)FS_MAXFILENAME;

    std::vector<std::string> parts;
    int used = 1; // leading '/'

    // Add as many max-length components as possible, leaving room for final component.
    // Each additional component adds 1 slash + len.
    while (true) {
        int remaining = maxPath - used;
        if (remaining <= 0) break;

        // Need at least "/x" (2 chars) for a new component unless this is the final component.
        // We'll stop when remaining can be satisfied by a final component (with its leading slash).
        // Final component requires: 1 slash + len(final) where 1 <= len(final) <= maxName.
        if (remaining >= 2 && remaining <= (1 + maxName)) break;

        // Add a maxName component if we can still leave room for a valid final component.
        // Adding this component costs (1 + maxName).
        if (remaining - (1 + maxName) < 2) break;

        parts.push_back(std::string(maxName, 'a' + (int)(parts.size() % 26)));
        used += 1 + maxName;
    }

    // Final component length to hit exactly maxPath.
    int finalLen = maxPath - used - 1; // minus the slash before final component
    // Actually: used currently counts leading '/', plus "/part" for each existing part.
    // To add final part: +1 slash + finalLen must reach maxPath.
    finalLen = maxPath - used - 1;
    // If we have no parts yet, used==1 and maxPath should be >=2, finalLen computed accordingly.
    if (finalLen < 1) finalLen = 1;
    if (finalLen > maxName) finalLen = maxName;

    // Recompute to ensure exact length; adjust by trimming/growing final within bounds.
    // Desired total length: 1 + sum_i(1+len_i) == maxPath
    // So finalLen should be: maxPath - 1 - sum(existing (1+len))
    int sumExisting = 0;
    for (auto &p : parts) sumExisting += 1 + (int)p.size();
    finalLen = maxPath - 1 - sumExisting - 1; // minus the slash before final
    if (finalLen < 1) finalLen = 1;
    if (finalLen > maxName) finalLen = maxName;

    parts.push_back(std::string(finalLen, 'z'));

    std::string path = "/";
    for (size_t i = 0; i < parts.size(); i++) {
        if (i != 0) path += "/";
        path += parts[i];
    }

    // If we missed by a little (due to bounds), trim the last component (still valid).
    if ((int)path.size() > maxPath) {
        int overflow = (int)path.size() - maxPath;
        if (overflow > 0 && (int)parts.back().size() - overflow >= 1) {
            parts.back().resize(parts.back().size() - overflow);
        }
        path = "/";
        for (size_t i = 0; i < parts.size(); i++) {
            if (i != 0) path += "/";
            path += parts[i];
        }
    }

    // Must be <= FS_MAXPATHNAME by construction, and we try to hit exactly.
    assert((int)path.size() <= maxPath);
    return path;
}

static std::string parent_of(const std::string& p) {
    auto pos = p.find_last_of('/');
    if (pos == std::string::npos || pos == 0) return "/";
    return p.substr(0, pos);
}

static std::string base_of(const std::string& p) {
    auto pos = p.find_last_of('/');
    if (pos == std::string::npos) return p;
    return p.substr(pos + 1);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "usage: " << argv[0] << " <server> <port>\n";
        return 1;
    }

    const std::string user((int)FS_MAXUSERNAME, 'u'); // max-length username
    fs_clientinit(argv[1], atoi(argv[2]));

    // Build a max-length pathname and create ONLY the parent directory chain,
    // then create the final directory and delete it (empty), then delete parents upward.
    std::string full = make_max_path();

    // Split into components
    std::vector<std::string> comps;
    {
        size_t i = 1;
        while (i < full.size()) {
            size_t j = full.find('/', i);
            if (j == std::string::npos) j = full.size();
            comps.push_back(full.substr(i, j - i));
            i = j + 1;
        }
    }

    // Create directories progressively: /c0, /c0/c1, ...
    std::string cur = "";
    for (size_t i = 0; i < comps.size(); i++) {
        cur += "/" + comps[i];
        int st = fs_create(user.c_str(), cur.c_str(), 'd');
        assert(st == 0);
    }

    // Now delete from deepest up to root (each is empty after deleting child).
    for (int i = (int)comps.size() - 1; i >= 0; i--) {
        int st = fs_delete(user.c_str(), cur.c_str());
        assert(st == 0);
        // move to parent
        size_t pos = cur.find_last_of('/');
        if (pos == 0) break;
        cur = cur.substr(0, pos);
    }

    return 0;
}