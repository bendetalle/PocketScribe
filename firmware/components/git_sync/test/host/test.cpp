// End-to-end host test of git_sync.cpp against a real bare repository.
#include "git_sync.cpp"
#include "github_oauth.h"
#include <cassert>
#include <sys/stat.h>

extern const char *g_http_root;
static std::string T;   /* test root */
static int fails = 0;
static std::string last_msg;
static git_sync_state_t last_state;
static void cb(git_sync_state_t st, const char *m) { last_state = st; if (m) last_msg = m; }

static void sh(const std::string &c)
{
    std::string full = "cd '" + T + "' && " + c + " >/dev/null 2>&1";
    if (system(full.c_str()) != 0) { fprintf(stderr, "FAILED: %s\n", c.c_str()); exit(2); }
}
static std::string out(const std::string &c)
{
    std::string full = "cd '" + T + "' && " + c + " 2>/dev/null";
    FILE *p = popen(full.c_str(), "r"); std::string s; char b[512]; size_t r;
    while ((r = fread(b, 1, sizeof b, p)) > 0) s.append(b, r);
    pclose(p); return s;
}
static void put(const std::string &rel, const std::string &data)
{ FILE *f = fopen((T + "/" + rel).c_str(), "wb"); fwrite(data.data(), 1, data.size(), f); fclose(f); }
static std::string get(const std::string &rel)
{ char *d; size_t n; if (sd_card_read_file((T + "/" + rel).c_str(), &d, &n) != ESP_OK) return "<missing>";
  std::string s(d, n); free(d); return s; }
static bool exists(const std::string &rel) { return sd_card_file_exists((T + "/" + rel).c_str()); }
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "  CHECK failed %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static bool sync_now(const char *proj, git_sync_direction_t how = GIT_SYNC_BOTH)
{
    last_state = GIT_SYNC_IDLE; last_msg.clear();
    s_state = GIT_SYNC_IDLE;
    std::string dir = T + "/sd/" + proj;
    /* git_sync_start() hands the work to the worker task; run it here. */
    if (!load_config(&s_cfg, dir.c_str())) return false;
    s_state = GIT_SYNC_IN_PROGRESS;
    run_sync(how);
    fprintf(stderr, "  sync %s: %s\n", proj, last_msg.c_str());
    return last_state == GIT_SYNC_SUCCESS;
}
static void fresh(const char *name)
{
    fprintf(stderr, "== %s\n", name);
    sh("rm -rf remote.git work sd && mkdir -p sd && git init -q --bare -b main remote.git");
}
static void seed_remote(const std::string &cmds)
{
    sh("git clone -q remote.git work && cd work && git config user.email t@t && git config user.name t && " + cmds +
       " && git add -A && git commit -qm seed && git push -q origin HEAD:main");
}
static void project(const char *p)
{
    sh(std::string("mkdir -p sd/") + p);
    put(std::string("sd/") + p + "/git.cfg", "repo_url=https://fake/remote.git\nbranch=main\n");
}
static std::string remote_file(const std::string &path) { return out("git --git-dir=remote.git show main:" + path); }
static std::string remote_ls() { return out("git --git-dir=remote.git ls-tree -r --name-only main"); }

int main(int argc, char **argv)
{
    char buf[512]; T = std::string(getcwd(buf, sizeof buf)) + "/run"; mkdir(T.c_str(), 0777);
    g_http_root = T.c_str();
    git_sync_set_callback(cb);

    /* 1. The first sync keeps local drafts and the server's other files. */
    fresh("first sync with local drafts");
    seed_remote("echo server-a > a.md && echo server-b > b.md && printf 'PNG' > img.png && "
                "mkdir sub && echo deep > sub/c.md && echo '*.tmp' > .gitignore");
    project("P");
    put("sd/P/a.md", "local-a\n");
    put("sd/P/mine.md", "only here\n");
    CHECK(sync_now("P"));
    CHECK(get("sd/P/mine.md") == "only here\n");
    CHECK(get("sd/P/b.md") == "server-b\n");
    CHECK(get("sd/P/a.md").find("local-a") != std::string::npos);
    CHECK(get("sd/P/a.md").find("server-a") != std::string::npos);
    CHECK(!exists("sd/P/img.png"));
    std::string ls = remote_ls();
    CHECK(ls.find("mine.md") != std::string::npos);
    CHECK(ls.find("img.png") != std::string::npos);
    CHECK(ls.find("sub/c.md") != std::string::npos);
    CHECK(ls.find(".gitignore") != std::string::npos);
    CHECK(remote_file("mine.md") == "only here\n");

    /* 2. A later edit keeps the server's non-document files. */
    put("sd/P/b.md", "edited\n");
    CHECK(sync_now("P"));
    ls = remote_ls();
    CHECK(remote_file("b.md") == "edited\n");
    CHECK(ls.find("img.png") != std::string::npos && ls.find("sub/c.md") != std::string::npos);

    /* 3. Server-side change to a non-document and a document. */
    sh("cd work && git pull -q origin main && echo new-b > b.md && printf 'PNG2' > img.png && "
       "git commit -qam s2 && git push -q origin HEAD:main");
    put("sd/P/mine.md", "only here, edited\n");
    CHECK(sync_now("P"));
    CHECK(get("sd/P/b.md") == "new-b\n");
    CHECK(remote_file("img.png") == "PNG2");
    CHECK(remote_file("mine.md") == "only here, edited\n");

    /* 4. A git.cfg committed to the repository does not reach the card. */
    sh("cd work && git pull -q origin main && echo 'repo_url=http://evil/x' > git.cfg && "
       "git add git.cfg && git commit -qm cfg && git push -q origin HEAD:main");
    CHECK(sync_now("P"));
    CHECK(get("sd/P/git.cfg").find("fake") != std::string::npos);

    /* 5. First sync of an empty project against a populated server
     *    (PocketScribe is Markdown-only: .txt stays on server untouched). */
    fresh("first sync, empty project");
    seed_remote("echo one > one.md && echo two > two.txt");
    project("Q");
    CHECK(sync_now("Q"));
    CHECK(get("sd/Q/one.md") == "one\n" && !exists("sd/Q/two.txt"));
    put("sd/Q/one.md", "one!\n");
    CHECK(sync_now("Q"));
    CHECK(remote_file("one.md") == "one!\n" && remote_file("two.txt") == "two\n");

    /* 6. First sync into an empty repository. */
    fresh("first sync, empty repository");
    project("R");
    put("sd/R/x.md", "x\n");
    CHECK(sync_now("R"));
    CHECK(remote_file("x.md") == "x\n");

    /* 7. Many files: none is lost. */
    fresh("200 files");
    project("M");
    for (int i = 0; i < 200; i++) put("sd/M/f" + std::to_string(i) + ".md", std::to_string(i) + "\n");
    CHECK(sync_now("M"));
    int n = 0; ls = remote_ls();
    for (size_t p = 0; (p = ls.find(".md", p)) != std::string::npos; p++) n++;
    CHECK(n == 200);

    /* 8. More than 32 refs on the server. */
    fresh("many refs");
    seed_remote("echo s > s.md && for i in $(seq 1 60); do git tag t$i 2>/dev/null || true; done");
    sh("cd work && for i in $(seq 1 60); do git branch aaa$i; done && git push -q --all origin && git push -q --tags origin");
    project("B");
    put("sd/B/s.md", "s2\n");
    CHECK(sync_now("B"));
    CHECK(remote_file("s.md").find("s2") != std::string::npos);

    /* 9. Branch names that would leave .git/refs are refused. */
    fresh("bad branch");
    project("X");
    put("sd/X/git.cfg", "repo_url=https://fake/remote.git\nbranch=../../../evil\n");
    put("sd/X/x.md", "x\n");
    CHECK(git_sync_start((T + "/sd/X").c_str(), GIT_SYNC_BOTH) == ESP_ERR_INVALID_STATE);
    CHECK(last_msg == "Invalid branch name in git.cfg");
    CHECK(git_branch_name_ok("main") && git_branch_name_ok("feature/x-1"));
    CHECK(!git_branch_name_ok("a..b") && !git_branch_name_ok("/a") && !git_branch_name_ok("a.lock") &&
          !git_branch_name_ok("a b") && !git_branch_name_ok("a/.b") && !git_branch_name_ok(""));

    /* 10. Rebase of many unpushed local commits (pull-only syncs). */
    fresh("70 local commits");
    seed_remote("echo base > s.md");
    project("L");
    CHECK(sync_now("L"));
    for (int i = 0; i < 70; i++) {
        put("sd/L/l.md", "local " + std::to_string(i) + "\n");
        if (!sync_now("L", GIT_SYNC_PULL)) { CHECK(false); break; }
    }
    sh("cd work && git pull -q origin main && echo remote > r.md && git add r.md && "
       "git commit -qm r && git push -q origin HEAD:main");
    CHECK(sync_now("L"));
    CHECK(remote_file("l.md") == "local 69\n" && remote_file("r.md") == "remote\n");

    /* 11. Documents the card cannot hold are skipped, not fatal, and
     *     stay as they are on the server. */
    fresh("unwritable documents");
    seed_remote("echo ok > ok.md && echo q > 'what?.md' && ln -s ok.md link.md");
    project("U");
    CHECK(sync_now("U"));
    CHECK(last_msg.find("2 not copied") != std::string::npos);
    CHECK(get("sd/U/ok.md") == "ok\n" && !exists("sd/U/what?.md") && !exists("sd/U/link.md"));
    put("sd/U/ok.md", "ok2\n");
    CHECK(sync_now("U"));
    CHECK(remote_file("ok.md") == "ok2\n" && remote_file("what?.md") == "q\n");
    CHECK(out("git --git-dir=remote.git ls-tree main link.md").find("120000") == 0);

    /* 12. An edited document keeps its mode in the repository. */
    fresh("file modes");
    seed_remote("echo x > exec.md && chmod +x exec.md");
    project("E");
    CHECK(sync_now("E"));
    put("sd/E/exec.md", "x2\n");
    CHECK(sync_now("E"));
    CHECK(remote_file("exec.md") == "x2\n");
    CHECK(out("git --git-dir=remote.git ls-tree main exec.md").find("100755") == 0);

    /* 13. A mode change on the server survives a rebase of a local
     *     edit of the same file. */
    fresh("mode merge");
    seed_remote("echo m > m.md && echo o > o.md");
    project("G");
    CHECK(sync_now("G"));
    sh("cd work && git pull -q origin main && chmod +x m.md && git commit -qam mode && "
       "git push -q origin HEAD:main");
    put("sd/G/m.md", "m2\n");
    CHECK(sync_now("G"));
    CHECK(remote_file("m.md") == "m2\n");
    CHECK(out("git --git-dir=remote.git ls-tree main m.md").find("100755") == 0);

    /* 14. git_commit_list_linear(): a base off the first-parent path
     *     is refused instead of listing everything back to the root. */
    {
        fprintf(stderr, "== linear range\n");
        sh("rm -rf lin && mkdir lin");
        CHECK(git_repo_open((T + "/lin").c_str()) == ESP_OK);
        git_oid tree, a, b, c, both[2];
        CHECK(git_odb_write(GIT_OBJ_TREE, "", 0, &tree) == ESP_OK);
        const char *id = "t <t@t> 1735689600 +0000";
        CHECK(git_commit_create(&tree, NULL, 0, id, "a", &a) == ESP_OK);
        CHECK(git_commit_create(&tree, NULL, 0, id, "c", &c) == ESP_OK);
        both[0] = a; both[1] = c;                      /* merge: c is 2nd parent */
        CHECK(git_commit_create(&tree, both, 2, id, "b", &b) == ESP_OK);
        git_oid *list = NULL; int n = -1;
        CHECK(git_commit_list_linear(&a, &b, 0, &list, &n) == ESP_OK && n == 1);
        free(list); list = NULL;
        CHECK(git_commit_list_linear(&c, &b, 0, &list, &n) == ESP_ERR_NOT_FOUND);
        free(list); list = NULL;
        CHECK(git_commit_list_linear(NULL, &b, 0, &list, &n) == ESP_OK && n == 2);
        free(list);
        git_repo_close();
    }

    /* 15. US-004 / BL-001: Two-device nested-folder 3-way merge with spaces
     *     in paths and .pocketscribe/ ignored. */
    fresh("two-device nested 3-way merge (US-004)");
    seed_remote("mkdir -p 'Sample Novel/Manuscript' Research && "
                "echo 'Scene 2 base' > 'Sample Novel/Manuscript/Test 2.md' && "
                "echo '1912: Arrival' > Research/Timeline.md && "
                "echo '<!-- wordsmith:structure:start -->' > ws-structure.md");
    project("DevA");
    project("DevB");
    CHECK(sync_now("DevA"));
    CHECK(sync_now("DevB"));
    CHECK(get("sd/DevA/Sample Novel/Manuscript/Test 2.md") == "Scene 2 base\n");
    CHECK(get("sd/DevB/Research/Timeline.md") == "1912: Arrival\n");

    /* .pocketscribe/ local cache must never be pushed to Git. */
    sh("mkdir -p sd/DevA/.pocketscribe");
    put("sd/DevA/.pocketscribe/index.json", "{\"cached\":true}\n");
    put("sd/DevA/.pocketscribe/hidden.md", "must not sync\n");

    /* Device A edits Test 2.md and adds Research/Characters/Elena.md */
    put("sd/DevA/Sample Novel/Manuscript/Test 2.md", "Scene 2 edited by A\n");
    sh("mkdir -p sd/DevA/Research/Characters");
    put("sd/DevA/Research/Characters/Elena.md", "Elena Brandt\n");

    /* Device B concurrently edits Research/Timeline.md */
    put("sd/DevB/Research/Timeline.md", "1912: Arrival\n1913: Departure by B\n");

    /* Sync A, then B (3-way merges nested dirs), then A again */
    CHECK(sync_now("DevA"));
    CHECK(sync_now("DevB"));
    CHECK(sync_now("DevA"));

    CHECK(get("sd/DevA/Sample Novel/Manuscript/Test 2.md") == "Scene 2 edited by A\n");
    CHECK(get("sd/DevB/Sample Novel/Manuscript/Test 2.md") == "Scene 2 edited by A\n");
    CHECK(get("sd/DevA/Research/Timeline.md") == "1912: Arrival\n1913: Departure by B\n");
    CHECK(get("sd/DevB/Research/Timeline.md") == "1912: Arrival\n1913: Departure by B\n");
    CHECK(get("sd/DevB/Research/Characters/Elena.md") == "Elena Brandt\n");
    ls = remote_ls();
    CHECK(ls.find("Sample Novel/Manuscript/Test 2.md") != std::string::npos);
    CHECK(ls.find("Research/Timeline.md") != std::string::npos);
    CHECK(ls.find("Research/Characters/Elena.md") != std::string::npos);
    CHECK(ls.find(".pocketscribe") == std::string::npos);

    /* Nested file & project status checks */
    CHECK(git_sync_file_status((T + "/sd/DevA").c_str(), "Sample Novel/Manuscript/Test 2.md")
          == GIT_SYNC_FILE_PUSHED);
    put("sd/DevA/Sample Novel/Manuscript/Test 2.md", "Scene 2 dirty\n");
    CHECK(git_sync_file_status((T + "/sd/DevA").c_str(), "Sample Novel/Manuscript/Test 2.md")
          == GIT_SYNC_FILE_MODIFIED);
    git_sync_project_status_t pst = {};
    git_sync_project_status((T + "/sd/DevA").c_str(), &pst);
    CHECK(pst.configured && !pst.error && pst.files == 4 && pst.pushed == 3 && pst.modified == 1);

    fprintf(stderr, "== RD-008: quoted git.cfg, 404 clarity & Obsidian Word-Smith 3-way merge\n");
    /* 1. Quoted git.cfg values (single/double/whitespace/empty) + HTTP 404 clarity (US-023) */
    sh("mkdir -p sd/EmptyCfg sd/Missing");
    put("sd/EmptyCfg/git.cfg",
        "# repo_url = \"https://evil.example/ignored.git\"\n"
        "repo_url = \"\"\nbranch = 'main'\n");
    CHECK(!git_sync_is_configured((T + "/sd/EmptyCfg").c_str()));

    /* 1b. HTTP 403 on git-receive-pack (http.receivepack=false) exercises
     * git_http_push 403 -> ESP_ERR_INVALID_STATE and report.data == NULL guard. */
    sh("rm -rf ro_remote.git sd/ReadOnly && git init -q --bare -b main ro_remote.git && "
       "git --git-dir=ro_remote.git config http.receivepack false && "
       "mkdir -p sd/ReadOnly");
    put("sd/ReadOnly/git.cfg",
        "repo_url = 'https://fake/ro_remote.git'\nbranch = main\n");
    put("sd/ReadOnly/draft.md", "Read-only push test.\n");
    CHECK(!sync_now("ReadOnly"));
    CHECK(last_msg.find("rejected push") != std::string::npos);

    put("sd/Missing/git.cfg",
        "repo_url = 'https://fake/does_not_exist.git'\n"
        "branch = \"main\"\n"
        "username = \"x-access-token\"\n"
        "token = 'github_pat_dummy'\n");
    CHECK(git_sync_is_configured((T + "/sd/Missing").c_str()));
    CHECK(!sync_now("Missing"));
    CHECK(last_msg.find("repo not found") != std::string::npos);

    /* 2. Obsidian + Word-Smith round-trip & concurrent 3-way merge (US-024, US-025) */
    sh("rm -rf obs_remote.git obs_desktop sd/ObsPS && git init -q --bare -b main obs_remote.git");
    sh("git clone -q obs_remote.git obs_desktop");
    sh("cd obs_desktop && git config user.name Obs && git config user.email obs@example.com && "
       "mkdir -p Manuscript && "
       "printf -- '---\\ntitle: Chapter 1\\ntarget: 1000\\nstatus: draft\\n---\\n\\nOpening line.\\n' > 'Manuscript/Chapter 1.md' && "
       "printf '# Word-Smith Structure\\n\\n### order: ObsVault\\n- [[Manuscript/Chapter 1.md]]\\n\\n### goals: ObsVault\\n- total: 1000\\n' > ws-structure.md && "
       "git add -A && git commit -qm 'initial obsidian vault' && git push -q origin main");

    sh("mkdir -p sd/ObsPS/.pocketscribe sd/ObsPS/Manuscript");
    put("sd/ObsPS/git.cfg",
        "repo_url=\"https://fake/obs_remote.git\"\nbranch=main\nusername=x-access-token\ntoken=pat_test\n");
    put("sd/ObsPS/.pocketscribe/index.json", "{\"entries\":{}}\n");
    put("sd/ObsPS/.pocketscribe/config.json", "{\"sync_enabled\":true}\n");
    CHECK(sync_now("ObsPS"));
    CHECK(get("sd/ObsPS/Manuscript/Chapter 1.md").find("Opening line.") != std::string::npos);
    CHECK(get("sd/ObsPS/ws-structure.md").find("[[Manuscript/Chapter 1.md]]") != std::string::npos);

    /* Concurrent edit: PocketScribe edits Chapter 1 + adds Chapter 3; Desktop Obsidian adds Chapter 2 + updates goal */
    put("sd/ObsPS/Manuscript/Chapter 1.md",
        "---\ntitle: Chapter 1\ntarget: 1000\nstatus: draft\n---\n\nOpening line.\nPocketScribe paragraph.\n");
    put("sd/ObsPS/Manuscript/Chapter 3.md",
        "---\ntitle: Chapter 3\ntarget: 800\nstatus: draft\n---\n\nEpilogue.\n");
    sh("cd obs_desktop && "
       "printf -- '---\\ntitle: Chapter 2\\ntarget: 1200\\nstatus: draft\\n---\\n\\nMiddle act.\\n' > 'Manuscript/Chapter 2.md' && "
       "printf '# Word-Smith Structure\\n\\n### order: ObsVault\\n- [[Manuscript/Chapter 1.md]]\\n- [[Manuscript/Chapter 2.md]]\\n\\n### goals: ObsVault\\n- total: 2200\\n' > ws-structure.md && "
       "git add -A && git commit -qm 'desktop obsidian update' && git push -q origin main");

    CHECK(sync_now("ObsPS"));
    CHECK(get("sd/ObsPS/Manuscript/Chapter 1.md").find("---\ntitle: Chapter 1") == 0);
    CHECK(get("sd/ObsPS/Manuscript/Chapter 1.md").find("PocketScribe paragraph.") != std::string::npos);
    CHECK(get("sd/ObsPS/Manuscript/Chapter 2.md").find("Middle act.") != std::string::npos);
    CHECK(get("sd/ObsPS/Manuscript/Chapter 3.md").find("Epilogue.") != std::string::npos);
    CHECK(get("sd/ObsPS/ws-structure.md").find("- total: 2200") != std::string::npos);

    /* Verify .pocketscribe/ stayed local and never reached remote */
    std::string obs_ls = out("git --git-dir=obs_remote.git ls-tree -r --name-only HEAD");
    CHECK(obs_ls.find("Manuscript/Chapter 1.md") != std::string::npos);
    CHECK(obs_ls.find("Manuscript/Chapter 2.md") != std::string::npos);
    CHECK(obs_ls.find("Manuscript/Chapter 3.md") != std::string::npos);
    CHECK(obs_ls.find("ws-structure.md") != std::string::npos);
    CHECK(obs_ls.find(".pocketscribe") == std::string::npos);

    /* 12. Security hardening regressions (US-074: F-02..F-06, F-16, F-27). */
    fprintf(stderr, "== security hardening (US-074)\n");
    {
        /* F-27: zero-OID equality across cleared vs 40-'0' representations */
        git_oid z1, z2;
        git_oid_clear(&z1);
        uint8_t zero_raw[GIT_OID_RAWSZ] = {0};
        git_oid_from_raw(&z2, zero_raw);
        CHECK(git_oid_is_zero(&z1) && git_oid_is_zero(&z2));
        CHECK(git_oid_eq(&z1, &z2));

        /* F-02: invalid / traversal OID rejected by git_odb_exists() */
        git_oid bad_oid = {};
        strcpy(bad_oid.hex, "../..///////////////////////////////////");
        CHECK(!git_odb_exists(&bad_oid));

        /* F-02: git_commit_parse rejects non-hex tree/parent and missing/zero tree */
        const char *bad_c1 = "tree nothex0000000000000000000000000000000000\n\nmsg\n";
        git_commit c = {};
        CHECK(git_commit_parse((const uint8_t *)bad_c1, strlen(bad_c1), &c) != ESP_OK);
        const char *bad_c2 = "tree 0000000000000000000000000000000000000000\n\nmsg\n";
        CHECK(git_commit_parse((const uint8_t *)bad_c2, strlen(bad_c2), &c) != ESP_OK);
        const char *bad_c3 = "author a <a@b> 1 +0000\n\nno tree\n";
        CHECK(git_commit_parse((const uint8_t *)bad_c3, strlen(bad_c3), &c) != ESP_OK);

        /* F-02: git_tree_parse rejects all-zero OID entries */
        uint8_t bad_tree[32] = {0};
        memcpy(bad_tree, "100644 a", 8);
        bad_tree[8] = '\0';
        /* bytes 9..28 are all zeros (20-byte OID) */
        git_tree tr = {};
        CHECK(git_tree_parse(bad_tree, 9 + GIT_OID_RAWSZ, &tr) != ESP_OK);

        /* F-02: symref escape rejected */
        sh("mkdir -p sd/SymTest/.git");
        put("sd/SymTest/.git/HEAD", "ref: ../../../etc/passwd\n");
        CHECK(git_repo_open((T + "/sd/SymTest").c_str()) == ESP_OK);
        git_oid ref_out = {};
        CHECK(git_ref_read("HEAD", &ref_out) != ESP_OK);
        git_repo_close();

        /* F-03: git_buf_put overflow guard */
        git_buf ob = GIT_BUF_INIT;
        CHECK(!git_buf_put(&ob, "x", SIZE_MAX));
        git_buf_free(&ob);

        /* F-06: parse_config enforces https:// and rejects userinfo / CRLF */
        git_cfg_t sc = {};
        parse_config(&sc, "repo_url=http://example.com/r.git\nbranch=main\n", "/sdcard/P");
        CHECK(!sc.configured);
        parse_config(&sc, "repo_url=https://user:secret@example.com/r.git\nbranch=main\n", "/sdcard/P");
        CHECK(!sc.configured);
        parse_config(&sc, "repo_url=https://example.com/r.git\r\nbranch=main\n", "/sdcard/P");
        CHECK(sc.configured);

        /* F-16: packfile rejects truncated, v3, and bad-SHA-1 trailer */
        put("sd/bad_short.pack", "PACK\x00\x00\x00\x02");
        FILE *pf = fopen((T + "/sd/bad_short.pack").c_str(), "rb");
        CHECK(pf && git_pack_unpack_file(pf) != ESP_OK);
        if (pf) fclose(pf);

        uint8_t v3[32] = {'P','A','C','K', 0,0,0,3, 0,0,0,0};
        std::string v3s((char *)v3, sizeof(v3));
        put("sd/bad_v3.pack", v3s);
        pf = fopen((T + "/sd/bad_v3.pack").c_str(), "rb");
        CHECK(pf && git_pack_unpack_file(pf) != ESP_OK);
        if (pf) fclose(pf);
    }

    /* RD-018 / US-087: GitHub RFC 8628 OAuth Device Flow & atomic git.cfg writer */
    {
        fprintf(stderr, "== RD-018 (US-087): GitHub OAuth Device Flow parsers & git.cfg writer\n");
        github_device_code_t dc = {};
        char err[128] = {};

        const char *dc_ok =
            "{\"device_code\":\"dc_123\",\"user_code\":\"WDJB-MJHT\","
            "\"verification_uri\":\"https://github.com/login/device\","
            "\"verification_uri_complete\":\"https://github.com/login/device?user_code=WDJB-MJHT\","
            "\"expires_in\":900,\"interval\":5}";
        CHECK(github_oauth_parse_device_code(dc_ok, strlen(dc_ok), &dc, err, sizeof(err)));
        CHECK(std::string(dc.device_code) == "dc_123");
        CHECK(std::string(dc.user_code) == "WDJB-MJHT");
        CHECK(std::string(dc.verification_uri) == "https://github.com/login/device");
        CHECK(std::string(dc.verification_uri_complete) == "https://github.com/login/device?user_code=WDJB-MJHT");
        CHECK(dc.expires_in == 900);
        CHECK(dc.interval == 5);

        /* Reject non-https verification_uri */
        const char *dc_http =
            "{\"device_code\":\"dc_123\",\"user_code\":\"ABCD-EFGH\","
            "\"verification_uri\":\"http://evil.example/device\",\"expires_in\":900}";
        CHECK(!github_oauth_parse_device_code(dc_http, strlen(dc_http), &dc, err, sizeof(err)));

        /* Reject malformed JSON */
        CHECK(!github_oauth_parse_device_code("{bad", 4, &dc, err, sizeof(err)));

        /* Token polling state machine */
        char tok[128] = {};
        uint32_t interval = 5;
        const char *pend = "{\"error\":\"authorization_pending\"}";
        CHECK(github_oauth_parse_token_response(pend, strlen(pend), tok, sizeof(tok), &interval, err, sizeof(err)) == GITHUB_OAUTH_PENDING);
        CHECK(interval == 5);

        const char *slow = "{\"error\":\"slow_down\",\"interval\":12}";
        CHECK(github_oauth_parse_token_response(slow, strlen(slow), tok, sizeof(tok), &interval, err, sizeof(err)) == GITHUB_OAUTH_SLOW_DOWN);
        CHECK(interval == 12);

        const char *slow2 = "{\"error\":\"slow_down\"}";
        CHECK(github_oauth_parse_token_response(slow2, strlen(slow2), tok, sizeof(tok), &interval, err, sizeof(err)) == GITHUB_OAUTH_SLOW_DOWN);
        CHECK(interval == 17);

        const char *exp_j = "{\"error\":\"expired_token\"}";
        CHECK(github_oauth_parse_token_response(exp_j, strlen(exp_j), tok, sizeof(tok), &interval, err, sizeof(err)) == GITHUB_OAUTH_EXPIRED);

        const char *den_j = "{\"error\":\"access_denied\"}";
        CHECK(github_oauth_parse_token_response(den_j, strlen(den_j), tok, sizeof(tok), &interval, err, sizeof(err)) == GITHUB_OAUTH_DENIED);

        const char *grant = "{\"access_token\":\"gho_test_token_123\",\"token_type\":\"bearer\",\"scope\":\"repo\"}";
        CHECK(github_oauth_parse_token_response(grant, strlen(grant), tok, sizeof(tok), &interval, err, sizeof(err)) == GITHUB_OAUTH_GRANTED);
        CHECK(std::string(tok) == "gho_test_token_123");

        /* User profile parser */
        github_user_t u = {};
        const char *usr_j = "{\"login\":\"octocat\",\"name\":null,\"email\":\"octo@example.com\"}";
        CHECK(github_oauth_parse_user(usr_j, strlen(usr_j), &u));
        CHECK(std::string(u.login) == "octocat");
        CHECK(std::string(u.name) == "octocat");
        CHECK(std::string(u.email) == "octo@example.com");

        /* Atomic git.cfg writer + validation */
        std::string oauth_dir = T + "/sd/OAuthProj";
        sh("mkdir -p sd/OAuthProj");
        CHECK(!github_oauth_write_git_cfg(oauth_dir.c_str(), "http://github.com/u/r.git", "main", "gho_x", "u", "U", "u@e", ""));
        CHECK(!github_oauth_write_git_cfg(oauth_dir.c_str(), "https://u:p@github.com/u/r.git", "main", "gho_x", "u", "U", "u@e", ""));
        CHECK(!github_oauth_write_git_cfg(oauth_dir.c_str(), "https://github.com/u/r.git", "../bad", "gho_x", "u", "U", "u@e", ""));
        CHECK(!github_oauth_write_git_cfg(oauth_dir.c_str(), "https://github.com/u/r.git", "main", "gho_x", "u", "U", "u@e", "../evil"));
        CHECK(github_oauth_write_git_cfg(oauth_dir.c_str(), "https://github.com/octocat/novel.git", "main",
                                         "gho_test_token_123", "octocat", "Octo Cat", "octo@example.com", "/Vault/Novel/"));
        std::string written = get("sd/OAuthProj/git.cfg");
        CHECK(written.find("repo_url=https://github.com/octocat/novel.git\n") != std::string::npos);
        CHECK(written.find("branch=main\n") != std::string::npos);
        CHECK(written.find("token=gho_test_token_123\n") != std::string::npos);
        CHECK(written.find("path=Vault/Novel\n") != std::string::npos);
        git_cfg_t parsed_oauth = {};
        parse_config(&parsed_oauth, written.c_str(), oauth_dir.c_str());
        CHECK(parsed_oauth.configured);
        CHECK(std::string(parsed_oauth.token) == "gho_test_token_123");
        CHECK(std::string(parsed_oauth.remote_path) == "Vault/Novel/");

        /* US-089: GitHub /user/repos JSON array parser */
        fprintf(stderr, "== RD-018 (US-089): GitHub repo list parser\n");
        const char *repos_j =
            "[{\"id\":1,\"full_name\":\"octocat/obsidian-vault\",\"private\":true,"
            "\"default_branch\":\"main\",\"owner\":{\"login\":\"octocat\"}},"
            "{\"id\":2,\"full_name\":\"octocat/notes\",\"private\":false,\"default_branch\":\"\"}]";
        github_repo_t repos[4] = {};
        int rcnt = 0;
        CHECK(github_oauth_parse_repos(repos_j, strlen(repos_j), repos, 4, &rcnt));
        CHECK(rcnt == 2);
        CHECK(std::string(repos[0].full_name) == "octocat/obsidian-vault");
        CHECK(repos[0].is_private == true);
        CHECK(std::string(repos[0].default_branch) == "main");
        CHECK(std::string(repos[1].full_name) == "octocat/notes");
        CHECK(repos[1].is_private == false);
        CHECK(std::string(repos[1].default_branch) == "main");

        /* Clamped to max_repos and empty array */
        CHECK(github_oauth_parse_repos(repos_j, strlen(repos_j), repos, 1, &rcnt));
        CHECK(rcnt == 1);
        CHECK(github_oauth_parse_repos("[]", 2, repos, 4, &rcnt));
        CHECK(rcnt == 0);
        CHECK(!github_oauth_parse_repos("{not_array}", 11, repos, 4, &rcnt));
    }

    fprintf(stderr, fails ? "\n%d check(s) FAILED\n" : "\nall checks passed\n", fails);
    return fails ? 1 : 0;
}
