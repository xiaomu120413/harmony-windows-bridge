# 签名材料出库方案（M1）

## 问题
`tools/app/material/{ac,ce,fd}` 是 hvigor 加密签名密码（`storePassword`/`keyPassword`）的解密密钥材料，随仓库 git 跟踪提交（`git ls-files` 命中）。任何人克隆仓库后运行 `harmony/scripts/windows/decrypt-hvigor-password.js` 即可还原明文 keystore 密码。这与 README「不要提交签名材料」自相矛盾——加密的解密密钥本身已提交，加密形同虚设。

## 方案（需用户决策执行，本文档不执行任何 git 操作）

### 步骤 1：移除 git 跟踪（保留本地）
```bash
git rm --cached -r tools/app/material
```
- `--cached` 只移除 git 跟踪，本地文件保留（构建仍可用）。
- 提交后新克隆者无 material，需团队分发。

### 步骤 2：加入 .gitignore
在 `.gitignore` 加：
```
tools/app/material/
```

### 步骤 3：团队私有分发
- material 目录打包加密（如 7z/zip + 密码），密码通过面交/私有渠道（非仓库）分发给有权限的构建者。
- 或放团队私有 CI secret 存储，构建时注入。

### 步骤 4：CI/本地构建注入解密密钥
`signing-passwords.ps1` 已支持 env：`HAP_STORE_PASSWORD`/`HAP_KEY_PASSWORD`（:10-15）。CI 用 secret 注入这两个 env，本地构建者用环境变量或参数传入。这样 material 即使不在仓库，CI 也能解密 build-profile 的加密密码（或直接用 env 明文密码绕过 build-profile 加密）。

### 步骤 5（可选，破坏性）：git 历史重写
`git rm --cached` 只移除未来跟踪，**历史提交里仍有 material**（`git log -p` 可见）。彻底移除需重写历史：
- `git filter-repo --path tools/app/material --invert-paths`（推荐，需安装 git-filter-repo）
- 或 BFG `bfg --delete-folders material`
- **破坏性**：重写历史改变所有提交 SHA，团队需 `git reset --hard origin/main` + 强制拉取，开源仓库需公告。
- 仅当 material 曾公开泄露时才必须做；私有仓库可仅步骤 1-4 防止未来。

## 影响分析
- **新克隆者**：无 material，首次构建需团队分发 material 或用 env 密码。
- **CI**：用 secret 注入 `HAP_STORE_PASSWORD`/`HAP_KEY_PASSWORD`，不依赖 material。
- **现有本地**：material 保留本地，构建不受影响。
- **历史**：步骤 1-4 不改历史（material 仍在历史提交，但未来不跟踪）；步骤 5 重写历史彻底移除。

## 决策点（待用户）
1. 是否执行步骤 1-4（移除跟踪 + .gitignore + 团队分发 + CI env）？
2. 是否执行步骤 5（git 历史重写，破坏性）？仅当 material 曾公开泄露时建议。
3. material 分发渠道（私有 CI secret / 加密包面交 / 其他）？

## 状态
- **步骤 1-2 已执行**（2026-09-15）：`git rm --cached -r tools/app/material` + `.gitignore` 加入 `tools/app/material/`。
- **步骤 5 已执行**（2026-09-16）：`git filter-repo --path tools/app/material --invert-paths --force` 重写 484 提交移除 material 历史 + `git push --force origin main`（`e3a85d7→e5c83ba`）。material 从公开 GitHub 仓库历史移除。force push 前备份 material 到仓库外 + stash 未提交改动；force push 后从 stash index commit（9edf3024）恢复全部 untracked 新文件（22 个）+ 从备份恢复本地 material。
- **步骤 3-4 待用户执行**：material 团队私有分发 + CI env 注入 `HAP_STORE_PASSWORD`/`HAP_KEY_PASSWORD`（signing-passwords.ps1 已支持）。
- **GitHub fork/缓存待清除**：fork 仓库 + GitHub 对象缓存可能仍含旧 material，需联系 GitHub Support（support.github.com）请求清除敏感数据缓存 + 删除含旧历史的 fork。
- **backup-m1-filterrepo 分支**：保留重写前历史（含 material），建议确认无需恢复后 `git branch -D backup-m1-filterrepo` 删除 + `git reflog expire --expire=now --all && git gc --prune=now` 清本地残留对象。
- **本地 material**：从备份 `C:\Users\mu\Desktop\code\demo-material-backup` 恢复到 `tools/app/material/`（`.gitignore` 已忽略，不入 git）。
- 代码层 `signing-passwords.ps1` 已支持 env 注入（L4 修复）。

## M2：签名身份出库与轮换准备（2026-12-20 执行）

- 范围扩大：除 material 外，`tools/app/{muhub.p12,muhub.csr,muhub_debug.cer,muhub_debugDebug.p7b,muhub_release.cer,muhub_releaseRelease.p7b}`、`tools/hapsigner/{OpenHarmony.p12,OpenHarmonyApplication.pem,OpenHarmonyProfileDebug.pem,ohos_provision_debug.p7b}` 及历史中的 `freerdp-normal-profile.p7b` 全部出库。
- 已执行：.gitignore 增补（tools/app/、hapsigner 证书/配置、.signing-backup/）→ 两轮 `git filter-repo --invert-paths`（490 提交）→ `git push --force origin main`（8cf9f97→0118000）。跟踪与全历史校验均为 0 残留。远程仅存 main；`codex/revert-ca7d6ef` 远程已不存在（本地陈旧引用已 prune）。
- 本地材料：重写前备份至 `.signing-backup/`（已忽略），重写后恢复到 tools/app 与 tools/hapsigner，本地签名不受影响。
- 轮换准备：已用 keytool 生成 `tools/app/muhub-new.p12`（EC secp256r1，25 年）+ `muhub-new.csr`，强随机密码存 `.signing-backup/muhub-new-password.txt`（均不入库）。
- 待用户执行：① AGC 用新 CSR 签发 debug/release 证书与 profile 并替换旧材料（旧 p12 自 2026-05-26 起公开，且 M1 泄露的 material 可解密 build-profile 旧密码，旧密钥应视为已泄露，勿复用）；② 密码经 env（HAP_STORE_PASSWORD/HAP_KEY_PASSWORD）或 DevEco 重新加密注入；③ 联系 GitHub Support 清除旧历史的缓存视图与 fork（同 M1 待办）。
- 副作用披露：force-push 一并公开了此前唯一未推送的提交「feat: display passive RDP connection quality as signal bars」（重写后哈希随历史变化）；全部提交 SHA 已改变，旧哈希引用（CHANGELOG 等）失效。

### M2 后续：GitHub Support 缓存清除请求（待用户提交）

仓库当前无 fork（2026-12-20 经 API 核实 forks_count=0）。force-push 后旧提交对象仍可能经 GitHub 缓存/旧 SHA 访问，需在 support.github.com 提交清除请求，要点：

- 仓库：`xiaomu120413/harmony-windows-bridge`
- 请求清除 2026-12-20 force-push 之前的全部历史缓存与可访问对象（旧 head `8cf9f97` 及更早，含 M1 重写前的 `e3a85d7` 系历史）。
- 涉及敏感路径：`tools/app/muhub.p12`、`muhub.csr`、`muhub_debug.cer`、`muhub_debugDebug.p7b`、`muhub_release.cer`、`muhub_releaseRelease.p7b`、`tools/hapsigner/OpenHarmony.p12`、`OpenHarmonyApplication.pem`、`OpenHarmonyProfileDebug.pem`、`ohos_provision_debug.p7b`、历史中的 `freerdp-normal-profile.p7b`，以及 M1 已移除的 `tools/app/material/`。
- 说明：密钥材料已公开暴露，正在 AGC 轮换；请清除缓存视图并确认旧 SHA 不再可访问。

AGC 轮换步骤：用 `tools/app/muhub-new.csr` 在 AppGallery Connect 申请新的调试/发布证书 → 下载新 cer 与对应 debug/release profile → 替换 `tools/app/` 旧材料 → 脚本参数或 env 注入新密码（`.signing-backup/muhub-new-password.txt`）→ 重新签名验证安装。旧 muhub.p12 视为已泄露，不再用于任何新签名。
