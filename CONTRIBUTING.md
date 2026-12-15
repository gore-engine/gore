# Gore 开发与合入规范

所有功能开发都在独立分支上完成，通过 Pull Request（PR）合入 `main`。禁止直接向 `main` 提交或推送功能改动。合入前在功能分支上 rebase 到最新主干，让主干的新增提交保持线性。

## 开始开发

先确认当前分支和已有改动。新任务从最新的 `origin/main` 创建独立分支，已有 PR 则继续使用它的源分支。下面以 `dev/camera-controls` 为例。

```sh
git status -sb
git fetch origin
git switch --no-track -c dev/camera-controls origin/main
```

按改动目的拆分提交，回归测试与对应修复一起提交。按[开发指南](docs/development.md)验证受影响的模块。首次发布功能分支可用 `git push -u origin HEAD`。在 GitHub 创建目标为 `main` 的 PR，按[模板](.github/pull_request_template.md)写明行为变化、验证结果和风险。

## 合入前先 rebase

在 PR 的源分支上拉取最新引用，检查工作区是否干净、远端分支是否有其他人新增的提交。确认没有遗漏协作者的工作后再 rebase。

```sh
git fetch origin
git status -sb
git rebase origin/main
```

遇到冲突时，逐个解决当前提交的冲突，用 `git add <已解决的文件>` 暂存结果，执行 `git rebase --continue`，重复直到完成。需要退回操作前状态时用 `git rebase --abort`。不要把 `main` merge 回功能分支，也不要通过创建 merge commit 来解决冲突。

## 复测与合入

1. 重新运行受影响的测试，更新 PR 的验证记录。下面第一条命令应成功退出，表示分支包含最新主干。第二条应无输出，表示 PR 没有引入合并提交。

   ```sh
   git merge-base --is-ancestor origin/main HEAD
   git rev-list --merges origin/main..HEAD
   ```

2. 更新同一个 PR。正常推送使用 `git push`。若 rebase 改写了已发布的提交，核对远端旧提交后，仅对该功能分支使用 `git push --force-with-lease origin HEAD`。若推送被拒绝，先检查远端变化，禁止用 `--force` 覆盖。
3. 在 GitHub 核对最新提交的评审结果和 CI 检查。若 `main` 又有新提交，重复 rebase 和复测。
4. 在 PR 中选择 **Rebase and merge**，保留各个提交并避免生成合并提交。不要选择 **Create a merge commit**。
