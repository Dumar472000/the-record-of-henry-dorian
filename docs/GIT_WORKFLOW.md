# Git Workflow & GitHub Publishing Guide

This project follows **Game-Dev GitFlow** so the shipping branch is always clean and playable while engine, shader, and art work progresses safely in isolated branches.

---

## 1. Branch Topology (Game Dev Equivalent of `prod` / `dev`)

In web apps, the release branch is often called `prod` or `production`. In professional game development, the canonical branches are:

| Branch | Role | Direct Commits? | Merges From |
| :--- | :--- | :--- | :--- |
| **`main`** | **Shipping / Release (`prod`)** — Only tagged, fully tested playable milestones (`v0.1.0-phase0`, `v0.2.0-slice`, `v1.0.0`). | **Never** (PR / verified merge only) | `develop` (milestone releases), `hotfix/*` |
| **`develop`** | **Daily Integration / Playable Dev** — Always compiles cleanly under `/W4 /WX` and passes all `ctest` suites. | Avoid; prefer short-lived branches | `feature/*`, `fix/*`, `art/*`, `hotfix/*` |
| **`feature/<name>`** | New engine subsystems or gameplay features (e.g. `feature/ecs-core`, `feature/survival-warmth`). | Yes | Cut from `develop` → merge back to `develop` |
| **`fix/<name>`** | Non-urgent bug fixes (e.g. `fix/ledge-collision-jitter`). | Yes | Cut from `develop` → merge back to `develop` |
| **`art/<name>`** | Sprites, tilemaps, HLSL shaders, audio stems, and narrative dialogue passes. | Yes | Cut from `develop` → merge back to `develop` |
| **`hotfix/<name>`** | Emergency crash/save-corruption fixes on a shipped build. | Yes | Cut from `main` → merge back to **both** `main` and `develop` |

---

## 2. Commit Message Standard (Conventional Commits)

Format: `<type>(<optional-scope>): <imperative summary>`

- `feat(ecs): add generational sparse-set entity registry`
- `fix(render): prevent sub-pixel jitter on oblique ledge shadows`
- `art(shaders): add 6fps boiling crayon jitter pass`
- `test(survival): add hypothermia windchill drain vertical slice`
- `refactor(core): eliminate string lookups in asset handle registry`
- `docs(narrative): add Act III Foreshadowing Matrix`
- `chore(build): pin SDL3 release-3.4.0 in CMakeLists`

---

## 3. Daily Developer Flow

```powershell
# Start a new feature from up-to-date develop
git checkout develop
git pull origin develop
git checkout -b feature/my-feature

# Work with TDD, verify build + tests pass
.\scripts\build.ps1 -Test

# Commit cleanly and push branch
git add -A
git commit -m "feat(scope): short clear description"
git push -u origin feature/my-feature

# Merge into develop (or open a Pull Request on GitHub)
git checkout develop
git merge --no-ff feature/my-feature
git push origin develop
git branch -d feature/my-feature
```

### Cutting a Release Milestone to `main` (`prod`)
```powershell
git checkout main
git merge --no-ff develop -m "release: v0.1.0 Phase 0 foundation"
git tag -a v0.1.0 -m "Phase 0: C++20 SDL3 foundation, art pipeline, and bibles"
git push origin main --tags
```

---

## 4. First-Time GitHub Setup & Push (Account: `Dumar472000`)

The local Git repository already has `origin` configured to:
`https://github.com/Dumar472000/the-record-of-henry-dorian.git`

### Step-by-Step to Push to GitHub:
1. Go to **https://github.com/new** while signed in as **`Dumar472000`**.
2. Set **Repository name** to: `the-record-of-henry-dorian`
3. Choose **Private** or **Public** as you prefer.
4. **IMPORTANT:** Do **NOT** check "Add a README", "Add .gitignore", or "Choose a license" — leave the GitHub repository completely empty so there are no history conflicts.
5. Click **Create repository**.
6. In PowerShell inside this project folder (`c:\Users\alika\OneDrive\Desktop\Ahmed_Experimentations\Games`), run:
   ```powershell
   git push -u origin main
   git push -u origin develop
   ```
7. *(Optional Recommended Setting on GitHub)*: Go to **Settings → Branches → Branch protection rules** for `main`, and enable **"Require a pull request before merging"** so `main` stays a rock-solid shipping branch!
