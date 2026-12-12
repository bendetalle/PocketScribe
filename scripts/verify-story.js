#!/usr/bin/env node

/**
 * verify-story.js — Automated Git Branch & Commit Verification Hook
 * 
 * Enforces Bastow's Granularity Funnel & 3-Tier Traceability:
 * 1. Checks that commits strictly cite an active US-XXX story currently in the 🔥 NOW horizon.
 * 2. Rejects untracked commits, scope-creep modifications, and commits referencing retired/shipped stories.
 * 3. Validates feature branch naming conventions against active NOW initiatives.
 * 
 * Can run as:
 * - Git commit-msg hook: .git/hooks/commit-msg "$1"
 * - Standalone CLI check: node scripts/verify-story.js [commit-msg-or-file]
 * - Hook installer: node scripts/verify-story.js --install
 */

const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

// Determine workspace root (where sync-engine.js and Documentation/ live)
const WORKSPACE_ROOT = path.resolve(__dirname, '..');

// Helper to safely execute git commands using parameterized arguments (no shell injection)
function gitExec(args) {
  try {
    const argList = Array.isArray(args) ? args : args.replace(/^git\s+/, '').split(/\s+/).filter(Boolean);
    return execFileSync('git', argList, { cwd: WORKSPACE_ROOT, encoding: 'utf8', stdio: ['pipe', 'pipe', 'ignore'] }).trim();
  } catch (e) {
    return '';
  }
}

// Load workspace PM data using sync-engine or direct pm-data.json fallback
function loadActiveNowStories() {
  try {
    let state = null;
    const syncEnginePath = path.join(WORKSPACE_ROOT, 'sync-engine.js');
    if (fs.existsSync(syncEnginePath)) {
      try {
        const syncEngine = require(syncEnginePath);
        const res = syncEngine.readWorkspaceData(WORKSPACE_ROOT);
        state = res.state;
      } catch (err) {
        state = null;
      }
    }

    if (!state) {
      // Direct pm-data.json fallback for standalone projects
      const candidatePaths = [
        path.join(WORKSPACE_ROOT, 'Documentation', 'pm-data.json'),
        path.join(WORKSPACE_ROOT, 'pm-data.json')
      ];
      for (const p of candidatePaths) {
        if (fs.existsSync(p)) {
          try {
            state = JSON.parse(fs.readFileSync(p, 'utf8'));
            break;
          } catch (e) {}
        }
      }
    }

    if (!state) {
      return { activeStories: [], activeInitiatives: [], allStories: new Map() };
    }

    const initiatives = state.roadmap || [];
    const stories = state.stories || [];

    // Map of all stories for lookup
    const allStories = new Map();
    stories.forEach(s => allStories.set(s.id, s));

    // Find initiatives in NOW
    const nowInitiatives = initiatives.filter(i => (i.column || '').toLowerCase() === 'now');
    const nowInitiativeIds = new Set(nowInitiatives.map(i => i.id));

    // Find active stories belonging to NOW initiatives
    const activeStories = [];
    stories.forEach(s => {
      const belongsToNow = nowInitiativeIds.has(s.initiativeId);
      const isNotDone = (s.status || '').toLowerCase() !== 'done';
      if (belongsToNow) {
        activeStories.push({
          id: s.id,
          title: s.title,
          initiativeId: s.initiativeId,
          status: s.status,
          isNotDone
        });
      }
    });

    // Also include stories listed directly on NOW initiatives storyIds
    nowInitiatives.forEach(i => {
      (i.storyIds || []).forEach(sid => {
        if (!activeStories.some(as => as.id === sid)) {
          const s = allStories.get(sid);
          activeStories.push({
            id: sid,
            title: s ? s.title : '(Active Story)',
            initiativeId: i.id,
            status: s ? s.status : 'Active',
            isNotDone: s ? (s.status || '').toLowerCase() !== 'done' : true
          });
        }
      });
    });

    return {
      activeStories,
      activeInitiatives: nowInitiatives,
      allStories
    };
  } catch (err) {
    console.error('⚠️ Warning: Failed to parse PM data via sync-engine:', err.message);
    return { activeStories: [], activeInitiatives: [], allStories: new Map() };
  }
}

// Check branch name
function verifyBranch(activeStories, activeInitiatives) {
  const branch = gitExec('git rev-parse --abbrev-ref HEAD');
  if (!branch || branch === 'HEAD') return { valid: true };

  // Common root/release branches allowed unconditionally
  const rootBranches = ['main', 'master', 'develop', 'release'];
  if (rootBranches.includes(branch) || branch.startsWith('release/')) {
    return { valid: true, branch, isRoot: true };
  }

  // Check if branch mentions a US-XXX or RD-XXX
  const usMatch = branch.match(/US-\d+/i);
  const rdMatch = branch.match(/RD-\d+/i);

  if (usMatch) {
    const citedUs = usMatch[0].toUpperCase();
    const isActive = activeStories.some(s => s.id.toUpperCase() === citedUs);
    if (!isActive) {
      return {
        valid: false,
        branch,
        reason: `Branch '${branch}' cites story ${citedUs}, but it is not active in the 🔥 NOW horizon.`
      };
    }
  } else if (rdMatch) {
    const citedRd = rdMatch[0].toUpperCase();
    const isActive = activeInitiatives.some(i => i.id.toUpperCase() === citedRd);
    if (!isActive) {
      return {
        valid: false,
        branch,
        reason: `Branch '${branch}' cites initiative ${citedRd}, but it is not active in the 🔥 NOW horizon.`
      };
    }
  }

  return { valid: true, branch };
}

// Check commit message
function verifyCommitMessage(message, activeStories, allStories, activeInitiatives, options = {}) {
  if (!message || typeof message !== 'string') {
    return { valid: false, reason: 'Commit message is empty.' };
  }

  const cleanMessage = message.trim();

  // Exemption: standard automated git operations & governance updates
  const exemptPatterns = [
    /^Merge (branch|remote-tracking branch|pull request)/i,
    /^Revert "/i,
    /^(fixup|squash)!/i,
    /^Initial commit/i,
    /^release(\(.*?\))?:/i,
    /^chore\(release\):/i,
    /^(docs|chore)\((governance|agents|hooks)\):/i,
    /^docs:\s*(governance|agents)/i,
    /^(fix|chore)\(hotfix\):/i,
    /^\[hotfix\]/i
  ];

  for (const pattern of exemptPatterns) {
    if (pattern.test(cleanMessage)) {
      return { valid: true, exempted: true, reason: `Exempted system commit pattern: ${cleanMessage.split('\n')[0]}` };
    }
  }

  // If there are NO active initiatives or stories in NOW (e.g. cycle intermission)
  if (activeInitiatives.length === 0 && activeStories.length === 0) {
    return {
      valid: true,
      warn: true,
      reason: 'No initiatives or user stories currently committed to 🔥 NOW horizon. Verification gate open.'
    };
  }

  // Extract all US-XXX citations
  const matches = cleanMessage.match(/US-\d+/gi);

  if (!matches || matches.length === 0) {
    return {
      valid: false,
      reason: 'Missing active user story reference. Commits must cite an active story in 🔥 NOW (e.g., US-005).'
    };
  }

  // Check if story was already marked Done in HEAD (prior commit)
  function isStoryAlreadyDoneInHead(storyId) {
    try {
      const parentRef = options.isPostCommit ? 'HEAD~1' : 'HEAD';
      const headPmRaw = gitExec(['show', `${parentRef}:Documentation/pm-data.json`]) || gitExec(['show', `${parentRef}:pm-data.json`]);
      if (!headPmRaw) return false;
      const headJson = JSON.parse(headPmRaw);
      const headStory = (headJson.stories || []).find(s => s.id === storyId);
      if (headStory && (headStory.status || '').toLowerCase() === 'done') {
        return true;
      }
    } catch (e) {}
    return false;
  }

  // Check each cited story, looking for an active NOW story
  let firstRejectionReason = null;
  for (const rawId of matches) {
    const storyId = rawId.toUpperCase();
    const isActive = activeStories.some(s => s.id === storyId);

    if (isActive) {
      if (isStoryAlreadyDoneInHead(storyId)) {
        return {
          valid: false,
          reason: `Story ${storyId} is already marked 'Done' in HEAD (prior commit). Completed stories cannot be reused for new commits. To patch shipped work, spec a new story in NOW or use 'fix(hotfix): ...'.`
        };
      }
      return { valid: true, storyId };
    }

    if (!firstRejectionReason) {
      if (allStories.has(storyId)) {
        const historicalStory = allStories.get(storyId);
        firstRejectionReason = `Story ${storyId} is not active in the 🔥 NOW horizon (Status: '${historicalStory.status}', Initiative: '${historicalStory.initiativeId}'). Commits must strictly target active NOW stories to eliminate scope creep.`;
      } else {
        firstRejectionReason = `Story ${storyId} was not found in the project backlog.`;
      }
    }
  }

  return { valid: false, reason: firstRejectionReason || 'No valid active user story identified.' };
}

// Verify staged git changes for Bedrock Immutability and Empty-NOW Code Freeze
function verifyStagedIntegrity(activeInitiatives, activeStories, commitMessage, options = {}) {
  try {
    let stagedFilesStr = '';
    if (options.isPostCommit) {
      stagedFilesStr = gitExec('git diff HEAD~1..HEAD --name-only') || gitExec('git diff HEAD --name-only');
    } else {
      stagedFilesStr = gitExec('git diff --cached --name-only');
    }
    const stagedFiles = stagedFilesStr ? stagedFilesStr.split('\n').map(s => s.trim()).filter(Boolean) : [];
    if (stagedFiles.length === 0) return { valid: true };

    // 1. Bedrock Immutability Check
    const pmCandidate = stagedFiles.find(f => f.endsWith('pm-data.json'));
    if (pmCandidate) {
      const headPmRaw = gitExec(['show', `HEAD:${pmCandidate}`]);
      if (headPmRaw) {
        try {
          const headJson = JSON.parse(headPmRaw);
          // Prefer staged git index (git show :<file>), fall back to working file
          let currentJson = null;
          const stagedPmRaw = gitExec(['show', `:${pmCandidate}`]);
          if (stagedPmRaw) {
            try { currentJson = JSON.parse(stagedPmRaw); } catch (e) {}
          }
          if (!currentJson) {
            const currentPmFile = path.join(WORKSPACE_ROOT, pmCandidate);
            if (fs.existsSync(currentPmFile)) {
              currentJson = JSON.parse(fs.readFileSync(currentPmFile, 'utf8'));
            }
          }

          if (currentJson) {
            const headDone = (headJson.roadmap || []).filter(i => (i.column || '').toLowerCase() === 'done');
            const currentDoneMap = new Map((currentJson.roadmap || []).map(i => [i.id, i]));

            for (const oldInit of headDone) {
              const newInit = currentDoneMap.get(oldInit.id);
              if (!newInit) continue;

              // Check if bedrock array gained new entries
              const oldBedrock = new Set(oldInit.bedrock || []);
              const newBedrockItems = (newInit.bedrock || []).filter(b => !oldBedrock.has(b));
              if (newBedrockItems.length > 0) {
                return {
                  valid: false,
                  reason: `Initiative [${oldInit.id}] (${oldInit.title}) is in SHIPPED ('done') and is frozen production bedrock.\n   Retroactively appending to its Shipped Bedrock capabilities is strictly prohibited:\n   • Added: "${newBedrockItems.join('", "')}"\n\n💡 Solution: Shipped cards are immutable. Create a new candidate initiative in NEXT or LATER.`
                };
              }

              // Check if backlogIds gained new entries
              const oldBacklog = new Set(oldInit.backlogIds || []);
              const newBacklogIds = (newInit.backlogIds || []).filter(id => !oldBacklog.has(id));
              if (newBacklogIds.length > 0) {
                return {
                  valid: false,
                  reason: `Initiative [${oldInit.id}] is in SHIPPED ('done').\n   Attaching new Backlog Items (${newBacklogIds.join(', ')}) to an already-shipped card is strictly prohibited.\n\n💡 Solution: Backlog items must ground candidate initiatives in NEXT or LATER, or spawn a new candidate initiative.`
                };
              }

              // Check if storyIds gained new entries
              const oldStories = new Set(oldInit.storyIds || []);
              const newStoryIds = (newInit.storyIds || []).filter(id => !oldStories.has(id));
              if (newStoryIds.length > 0) {
                return {
                  valid: false,
                  reason: `Initiative [${oldInit.id}] is in SHIPPED ('done'). Adding new User Stories to a shipped initiative is strictly prohibited.`
                };
              }
            }
          }
        } catch (err) {}
      }
    }

    // 2. Physical Evidence Application Code Freeze Check
    const appFiles = stagedFiles.filter(f => {
      if (f.startsWith('Documentation/')) return false;
      if (f.startsWith('scripts/')) return false;
      if (f.startsWith('.githooks/')) return false;
      if (f.startsWith('.github/')) return false;
      if (f.endsWith('.md')) return false;
      if (f.endsWith('.json') && !f.includes('src/')) return false;
      if (f === 'LICENSE' || f === '.gitignore' || f.endsWith('ignore')) return false;
      return true;
    });

    if (appFiles.length > 0) {
      const cleanMsg = (commitMessage || '').trim();
      const isExplicitHotfixOrRelease = /^(fix|chore)\(hotfix\):|^\[hotfix\]|^release(\(.*?\))?:|^chore\(release\):/i.test(cleanMsg);
      const hasStoryCitation = /US-\d+/i.test(cleanMsg);

      // If NOW is empty, application code is strictly forbidden unless hotfix or release
      if (activeInitiatives.length === 0 && activeStories.length === 0) {
        if (!isExplicitHotfixOrRelease) {
          return {
            valid: false,
            reason: `[Empty-NOW Code Freeze Gate Failed]: Protected application code was modified (${appFiles.join(', ')}) while the 🔥 NOW horizon is completely empty.\n\n` +
                    `Commit labels like 'chore(governance):' cannot exempt application code.\n` +
                    `Under Bastow Granularity Funnel rules, all application modifications require an active initiative in NOW and a spec'd User Story (US-XXX).\n\n` +
                    `💡 Solution:\n` +
                    `   1. Promote a candidate initiative from NEXT into NOW.\n` +
                    `   2. Decompose into a User Story (US-XXX) with Given/When/Then scenarios.\n` +
                    `   3. Tag your commit with that US-XXX, or use 'fix(hotfix): ...' for emergency production patches.`
          };
        }
      } else {
        // If NOW is NOT empty, application code CANNOT be committed under docs or governance exemptions
        if (!isExplicitHotfixOrRelease && !hasStoryCitation) {
          return {
            valid: false,
            reason: `[Application Code Story Gate Failed]: Protected application code was modified (${appFiles.join(', ')}).\n\n` +
                    `System commit labels like 'chore(governance):' or 'docs:' are strictly forbidden from modifying application files.\n` +
                    `All application modifications must cite an active User Story in NOW (US-XXX) or use 'fix(hotfix): ...'.`
          };
        }
      }
    }
  } catch (err) {
    // If git commands fail, do not block
  }

  return { valid: true };
}

// Hook installer / uninstaller
function installGitHook() {
  try {
    // Configure git to use the version-controlled .githooks directory
    execSync('git config core.hooksPath .githooks', { cwd: WORKSPACE_ROOT });
    console.log('✅ Git hooks successfully configured: git config core.hooksPath .githooks');
    console.log('   Hook script: .githooks/commit-msg');
  } catch (err) {
    // Fallback to writing directly to .git/hooks/commit-msg
    const hooksDir = path.join(WORKSPACE_ROOT, '.git', 'hooks');
    if (!fs.existsSync(hooksDir)) {
      console.error(`❌ .git/hooks directory not found at ${hooksDir}. Is this a git repository?`);
      process.exit(1);
    }
    const hookFile = path.join(hooksDir, 'commit-msg');
    const hookScript = `#!/usr/bin/env sh
# PM Dashboard Automated Story Verification Hook (RD-007 / US-005)
node "${path.join(WORKSPACE_ROOT, 'scripts', 'verify-story.js')}" "$1"
`;
    try {
      fs.writeFileSync(hookFile, hookScript, { mode: 0o755 });
      console.log(`✅ Git commit-msg hook successfully installed to:\n   ${hookFile}`);
    } catch (writeErr) {
      console.log('ℹ️ Automatic hook installation requires user terminal execution.');
      console.log('👉 To enable the hook, run: git config core.hooksPath .githooks');
    }
  }
}

function uninstallGitHook() {
  try {
    execSync('git config --unset core.hooksPath', { cwd: WORKSPACE_ROOT });
    console.log('✅ Git core.hooksPath unset.');
  } catch (e) {
    // ignore if not set
  }
  const hookFile = path.join(WORKSPACE_ROOT, '.git', 'hooks', 'commit-msg');
  if (fs.existsSync(hookFile)) {
    try {
      fs.unlinkSync(hookFile);
      console.log(`✅ Git commit-msg hook uninstalled from:\n   ${hookFile}`);
    } catch (e) {
      // ignore
    }
  }
}

// Main execution routine
function run() {
  const args = process.argv.slice(2);

  if (args.includes('--install')) {
    installGitHook();
    process.exit(0);
  }

  if (args.includes('--uninstall')) {
    uninstallGitHook();
    process.exit(0);
  }

  const { activeStories, activeInitiatives, allStories } = loadActiveNowStories();

  // Branch check
  if (args.includes('--check-branch')) {
    const branchRes = verifyBranch(activeStories, activeInitiatives);
    if (!branchRes.valid) {
      console.error(`\n❌ [Branch Gate Failed]: ${branchRes.reason}`);
      console.error(`   Active NOW Stories: ${activeStories.map(s => s.id).join(', ') || 'None'}`);
      process.exit(1);
    }
    console.log(`✅ Branch verification passed: ${branchRes.branch || 'main'}`);
    process.exit(0);
  }

  // Obtain commit message
  let commitMessage = '';
  let isPostCommit = false;

  if (args.length > 0 && !args[0].startsWith('--')) {
    const candidate = args[0];
    if (fs.existsSync(candidate)) {
      // It's a file passed by git commit-msg hook ($1)
      commitMessage = fs.readFileSync(candidate, 'utf8');
      isPostCommit = false;
    } else {
      // Direct string passed
      commitMessage = candidate;
      isPostCommit = false;
    }
  } else {
    // Read from stdin or latest commit
    try {
      if (!process.stdin.isTTY) {
        commitMessage = fs.readFileSync(0, 'utf8');
        isPostCommit = false;
      } else {
        commitMessage = gitExec('git log -1 --pretty=%B');
        isPostCommit = true;
      }
    } catch (e) {
      commitMessage = '';
    }
  }

  // Check Bedrock Immutability and Empty-NOW Code Freeze
  const integrityResult = verifyStagedIntegrity(activeInitiatives, activeStories, commitMessage, { isPostCommit });
  if (!integrityResult.valid) {
    console.error('\n╔════════════════════════════════════════════════════════════════════════════╗');
    console.error('║  ❌ BEDROCK IMMUTABILITY & CODE FREEZE GATE FAILED (AGENTS.md)            ║');
    console.error('╚════════════════════════════════════════════════════════════════════════════╝');
    console.error(`\nReason:\n${integrityResult.reason}\n`);
    process.exit(1);
  }

  const result = verifyCommitMessage(commitMessage, activeStories, allStories, activeInitiatives, { isPostCommit });

  if (!result.valid) {
    console.error('\n╔════════════════════════════════════════════════════════════════════════════╗');
    console.error('║  ❌ GIT STORY VERIFICATION GATE FAILED (RD-007 / US-005)                   ║');
    console.error('╚════════════════════════════════════════════════════════════════════════════╝');
    console.error(`\nReason: ${result.reason}\n`);
    
    if (activeInitiatives.length > 0) {
      console.error('🔥 Active Initiatives in NOW:');
      activeInitiatives.forEach(i => {
        console.error(`   • [${i.id}] ${i.title}`);
      });
      console.error('\n📋 Active User Stories in NOW:');
      if (activeStories.length > 0) {
        activeStories.forEach(s => {
          console.error(`   • [${s.id}] ${s.title} (Initiative: ${s.initiativeId})`);
        });
      } else {
        console.error('   • (No user stories assigned to NOW yet)');
      }
    } else {
      console.error('⚠️ No active initiatives currently in the 🔥 NOW horizon.');
    }

    console.error('\nCommit Message Provided:');
    console.error('----------------------------------------');
    console.error(commitMessage ? commitMessage.trim() : '(empty)');
    console.error('----------------------------------------');
    console.error('\n💡 Solution:');
    console.error('   Tag your commit with an active story in NOW:');
    console.error('   git commit -m "feat(module): description (US-005)"\n');

    process.exit(1);
  }

  if (result.warn) {
    console.warn(`\n⚠️  [Story Verification Warning]: ${result.reason}`);
  } else if (result.exempted) {
    console.log(`\n✅ [Story Verification Passed]: ${result.reason}`);
  } else {
    console.log(`\n✅ [Story Verification Passed]: Commit is linked to active NOW story [${result.storyId}].`);
  }

  process.exit(0);
}

if (require.main === module) {
  run();
}

module.exports = {
  loadActiveNowStories,
  verifyCommitMessage,
  verifyBranch,
  verifyStagedIntegrity,
  run
};
