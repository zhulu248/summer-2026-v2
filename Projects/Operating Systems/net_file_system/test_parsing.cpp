// test_parse.cpp
// A single client test that tries to trigger realistic server-side request-parsing bugs
// using ONLY the 4 provided client functions.
//
// Idea: send “weird but plausible” inputs through libfs_client.o (untrusted clients),
// then do follow-up operations that will diverge if the server mis-parses / mis-validates.
// No stdout needed.

#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include "fs_client.h"

// Fill a block with a deterministic pattern that includes '\0' bytes.
static void fill_binary_pattern(char *buf, unsigned seed) {
    for (size_t i = 0; i < FS_BLOCKSIZE; i++) {
        // Byte pattern cycles through 0..255 but with plenty of zeros.
        unsigned v = (seed * 131u + (unsigned)i * 17u) & 0xFFu;
        buf[i] = static_cast<char>(v);
    }
    // Force early NULs and some non-ASCII bytes in the first few positions.
    buf[0] = '\0';
    buf[1] = static_cast<char>(0xFF);
    buf[2] = '\0';
    buf[3] = 'A';
    buf[4] = '\0';
}

static bool same_block(const char *a, const char *b) {
    return std::memcmp(a, b, FS_BLOCKSIZE) == 0;
}

static std::string repeat_char(char c, size_t n) {
    return std::string(n, c);
}

int main(int argc, char *argv[]) {
    if (argc != 3) return 1;

    fs_clientinit(argv[1], std::atoi(argv[2]));

    // --- Control setup (valid baseline) ---
    (void)fs_create("user1", "/control", 'd');
    (void)fs_create("user1", "/control/bin", 'f');
    (void)fs_create("user1", "/control/gap", 'f');

    char bin1[FS_BLOCKSIZE], bin2[FS_BLOCKSIZE], readback[FS_BLOCKSIZE];
    fill_binary_pattern(bin1, 1);
    fill_binary_pattern(bin2, 2);

    // Write/read binary data containing NUL bytes: catches servers that treat block data as C-strings.
    (void)fs_writeblock("user1", "/control/bin", 0, bin1);
    std::memset(readback, 0, sizeof(readback));
    (void)fs_readblock("user1", "/control/bin", 0, readback);

    // If the server mishandled NULs, disk contents differ; we still continue (disk diff is enough).
    if (!same_block(bin1, readback)) {
        // Amplify divergence: try another write/read cycle.
        (void)fs_writeblock("user1", "/control/bin", 0, bin2);
        (void)fs_readblock("user1", "/control/bin", 0, readback);
    }

    // Initialize /control/gap with one block.
    (void)fs_writeblock("user1", "/control/gap", 0, bin1);

    // --- Parsing/validation stress via “untrusted client” inputs ---

    // 1) Negative block number (should be rejected; buggy parsers sometimes coerce to 0 or huge unsigned).
    (void)fs_writeblock("user1", "/control/bin", -1, bin2);

    // 2) “Gap write” (block > size, not the immediate next block): should be rejected.
    // /control/gap currently size 1 (block 0). Block 2 should be invalid.
    (void)fs_writeblock("user1", "/control/gap", 2, bin2);

    // 3) Very large block index (should be rejected; catches atoi/overflow issues).
    (void)fs_readblock("user1", "/control/bin", 1000000000, readback);
    (void)fs_writeblock("user1", "/control/bin", 1000000000, bin2);

    // 4) Invalid create type (not 'f' or 'd'): should be rejected.
    (void)fs_create("user1", "/inv_type", 'x');

    // 5) Empty username (should be rejected for non-root objects).
    (void)fs_create("", "/inv_empty_user", 'd');
    (void)fs_create("", "/inv_empty_user/file", 'f');

    // 6) Username too long (should be rejected or at least not overflow/truncate silently).
    std::string long_user = "u" + repeat_char('a', FS_MAXUSERNAME + 10);
    (void)fs_create(long_user.c_str(), "/inv_long_user", 'd');
    (void)fs_create(long_user.c_str(), "/inv_long_user/file", 'f');

    // 7) Path missing leading slash (should be rejected).
    (void)fs_create("user1", "inv_noslash", 'd');

    // 8) Path ends with slash (should be rejected).
    (void)fs_create("user1", "/inv_trailing/", 'd');

    // 9) Path with repeated slashes (should be rejected; catches “normalization” / tokenization issues).
    (void)fs_create("user1", "/inv//double", 'd');

    // 10) Path with whitespace inside (client can pass it; message tokenization becomes ambiguous).
    // Buggy servers sometimes accept a prefix token as the pathname.
    (void)fs_create("user1", "/inv space", 'd');

    // 11) Username with whitespace (same ambiguity; server should reject).
    (void)fs_create("user 1", "/inv_user_space", 'd');

    // 12) Component name too long (should be rejected).
    // Put it under /control so traversal is valid; only name length is the issue.
    std::string too_long_name = repeat_char('n', FS_MAXFILENAME + 5);
    std::string too_long_path = std::string("/control/") + too_long_name;
    (void)fs_create("user1", too_long_path.c_str(), 'f');

    // 13) Use a directory where a file is required (type confusion during parsing/traversal).
    (void)fs_readblock("user1", "/control", 0, readback);
    (void)fs_writeblock("user1", "/control", 0, bin1);

    // 14) Try DELETE on root (should be rejected).
    (void)fs_delete("user1", "/");

    // 15) DELETE with weird spacing in username (server should reject).
    (void)fs_delete("user 1", "/control/bin");

    // 16) Create then delete with permission mismatch (catches parsers that mis-assign owner token).
    (void)fs_create("user1", "/inv_owner_token", 'd');
    (void)fs_delete("user2", "/inv_owner_token"); // should fail on correct server

    // Leave artifacts in place: on a correct server, most invalid ops do nothing;
    // on buggy servers, some will mutate disk state, which is what the autograder compares.
    return 0;
}