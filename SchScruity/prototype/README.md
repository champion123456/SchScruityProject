# 校园安全智能巡检 · 核心闭环原型

依据《高校校园安全智能巡检体系建设方案》实现的**可运行原型**，聚焦「计划 → 任务 → 现场记录 → 审核 → 隐患派发 → 处理反馈 → 核实关闭」主流程，覆盖管理端、巡检负责人端、巡检员移动端。

提供两种运行方式：

- `offline.html`：单文件离线版，双击即可在浏览器演示，无需 Python 和服务器，数据存在浏览器本地（右上角可重置）。
- `app.py`：Flask + Waitress + SQLite 服务版，适合继续开发。

## 方式一：单文件离线版（推荐先看效果）

直接用浏览器打开 `offline.html`（下载后双击，或拖入浏览器）。首次打开自动生成演示数据，所有操作保存在浏览器本地。

## 方式二：本地服务版

```bash
cd project/prototype
pip install -r requirements.txt
.venv/bin/python app.py
```

默认使用 **Waitress**（单进程多线程，非 Werkzeug 开发服务器）监听 `0.0.0.0:5000`。可用环境变量调整：

```bash
HOST=0.0.0.0 PORT=5000 THREADS=8 python3 app.py
```

也可用 WSGI 方式启动：

```bash
waitress-serve --listen=0.0.0.0:5000 wsgi:application
```

浏览器打开 <http://127.0.0.1:5000>。首次启动自动创建 SQLite 数据库 `prototype.db` 并写入演示数据。

依赖：Python 3.10+、Flask、Waitress（见 `requirements.txt`）。

### 服务器常驻（推荐）

在服务器上执行：

```bash
sudo ./run.sh
```

`run.sh` 会自动：没有 `.venv` 就创建 → 安装依赖 → 写入 systemd 服务 → 开机自启 → 立即启动。启动后 SSH 断开不影响服务。

常用管理命令：

```bash
./run.sh status      # 查看状态
sudo ./run.sh restart
sudo ./run.sh stop
sudo journalctl -u campus -f
```

内网已装好依赖时可减少联网检查：

```bash
sudo SKIP_PIP=1 ./run.sh
```

### 前台调试

本地调试或查看实时日志时使用：

```bash
./run.sh --foreground
```

前台模式会在当前终端运行 Waitress，关闭终端即停止。也可以手动使用 `deploy/campus.service` 安装 systemd，但通常不需要。

### 关于 .venv

`.venv` 不是 Windows 专用，但它是**和操作系统绑定的**：

- Windows 创建的是 `.venv\Scripts\python.exe`；
- Ubuntu 创建的是 `.venv/bin/python`；
- Windows 的 `.venv` 不能直接拷到 Ubuntu 用，必须在 Ubuntu 上重新创建：

```bash
cd /opt/campus-inspection
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt -i https://mirrors.aliyun.com/pypi/simple/
```

### 登录与安全

- 登录页使用**用户名 + 密码**，不再列出账号；每个浏览器会话首次访问都需要登录。
- 用户名使用英文，姓名仍显示中文。初始账号：

| 用户名 | 姓名 | 角色 |
| --- | --- | --- |
| admin | 张管理 | 管理员 |
| manager1 | 李负责 | 巡检负责人 |
| manager2 | 陈负责 | 巡检负责人 |
| inspector1 | 王巡检 | 巡检员 |
| inspector2 | 赵巡检 | 巡检员 |
| inspector3 | 刘巡检 | 巡检员 |

- 初始密码统一 `Campus@123`，登录后**不强制修改**，可自愿在右上角「修改密码」。
- 管理员可在「用户」页面新增用户、重置任意用户密码、停用/启用账号。
- 密码使用 **scrypt** 单向哈希存储（Werkzeug `generate_password_hash(method="scrypt")`），带随机盐，不保存明文、不可逆；连续 5 次密码错误锁定 5 分钟。
- 密码哈希保护的是数据库；网络传输仍需 HTTPS，否则密码在链路上是明文。
- 会话 Cookie 为 HttpOnly + SameSite=Lax；关闭浏览器后需要重新登录。HTTPS 环境可设置 `COOKIE_SECURE=1`。
- POST 请求校验 Origin/Referer，降低 CSRF 风险；响应增加 `X-Frame-Options`、`nosniff` 等安全头。
- 上传限制 10MB；SQL 全部参数化；密钥优先取 `PROTOTYPE_SECRET`，否则自动生成并保存在 `.secret_key`（权限 600）。
- 修改密码：右上角「修改密码」。忘记密码可在服务器执行：

```bash
.venv/bin/python manage.py reset-password admin
.venv/bin/python manage.py reset-all-passwords          # 全部重置为 Campus@123
.venv/bin/python manage.py reset-all-passwords 新密码   # 全部重置为指定密码
```

- 管理员页面：登录 admin 后点右上角「用户」，可新增用户、重置密码、停用账号。
- 命令行新建用户：

```bash
.venv/bin/python manage.py create-user inspector4 孙巡检 inspector --team T01 --post 巡查队员
```

### 数据库与磁盘占用

```bash
.venv/bin/python manage.py stats                # 查看数据库/上传目录占用和行数
.venv/bin/python manage.py vacuum               # 回收删除后的空闲页、压缩数据库
.venv/bin/python manage.py backup               # 备份数据库
.venv/bin/python manage.py photos               # 查看照片数量和占用
.venv/bin/python manage.py clean-orphan-photos  # 预演清理未被引用的旧照片
.venv/bin/python manage.py clean-orphan-photos --delete  # 确认后删除
```

- 数据库只存结构化数据，照片在 `static/uploads/`，所以磁盘主要被照片占用；
- 上传照片会**自动压缩**：最长边 1600px、JPEG 质量 82，明显小于手机原图；
- 定期清理不需要的历史照片/记录，然后执行 `vacuum` 回收空间；
- 已启用 WAL、`auto_vacuum=INCREMENTAL`、`PRAGMA optimize`；
- 长期运行按方案保留策略归档：日志至少 6 个月、照片在线 1 年。

### 企业微信接入

完整流程见 `deploy/wecom.md`：注册企业、自建应用、可信域名、OAuth、用户绑定、拉测试成员、内网注意事项。代码适配需要 CorpId、AgentId、Secret 和 HTTPS 域名。

### 更新代码（update.sh）

服务器上执行：

```bash
cd /opt/campus-inspection
chmod +x update.sh
sudo ./update.sh <新代码压缩包URL>
```

脚本会：下载新包 → 备份数据库到 `backups/` → 更新代码（保留 `prototype.db`、`static/uploads/`、`.venv`、`.secret_key`）→ 安装依赖 → 重启 `campus` 服务。只保留最近 10 份数据库备份。

### Nginx + HTTPS（正式使用）

- 现在直接访问 `http://IP:5000`，密码是明文传输，只适合测试；
- 正式使用让 **Nginx 监听 80/443**，把请求反代到本机 `127.0.0.1:5000`，由 Nginx 负责 HTTPS 证书；
- 示例配置见 `deploy/nginx.conf.example`，用 certbot 申请免费证书：

```bash
apt install -y certbot python3-certbot-nginx
certbot --nginx -d your-domain.example.com
```

- HTTPS 正常后，systemd 增加 `Environment=COOKIE_SECURE=1` 并重启；
- 安全组把 5000 关闭或限制来源 IP，只保留 80/443；`0.0.0.0/0` 表示允许整个互联网访问，风险较大。

### 并发与数据库

- 启动时启用 SQLite **WAL**，连接设置 `busy_timeout=15000`、`timeout=30`，写锁冲突会等待而不是立即报 `database is locked`；写操作另有 3 次重试。
- 每个请求独立连接、写操作短事务提交，不在请求前重复建表。
- 审核、派发、反馈、核实、发布等状态变更使用**条件更新**（`WHERE status=...`），并发下只有一个请求成功，其余提示“已被处理”，不会互相覆盖。
- 记录表增加唯一索引：同一任务同一提交人只允许一条有效记录，重复提交会被拦截。
- 已实测：10 个并发提交只产生 1 条记录；10 个并发审核只有 1 次生效；8 个并发指派只有 1 次生效，无锁报错。
- SQLite 是单写者模型，适合单实例 + 8–16 线程的校园规模。若后续要上多实例、更高写入并发或读写分离，按方案切换 **PostgreSQL**。

## 演示路径

| 端 | 账号 | 演示内容 |
| --- | --- | --- |
| 巡检员移动端 | inspector1（王巡检） | 接收今日任务 → 现场填报（正常/异常+照片）→ 提交 |
| 巡检负责人端 | manager1（李负责） | 审核记录（通过/退回补充）→ 指派隐患 → 核实关闭 |
| 管理员端 | admin（张管理） | 驾驶舱指标、统计分析、用户管理、新建并发布计划 |

建议流程：巡检员提交一条「发现异常」→ 负责人审核通过 → 负责人指派隐患给王巡检 → 王巡检反馈处理照片 → 负责人核实关闭 → 管理员查看驾驶舱与统计口径。退回分支：负责人填写补充要求退回 → 巡检员在任务中重新提交 → 审核历史保留上一版。

## 已实现范围

- 队伍、人员、角色（管理员 / 巡检负责人 / 巡检员）与登录、权限校验
- 基础数据管理：队伍、点位、检查事项的新增/编辑/启停（管理员端）
- 用户管理：管理员新增用户、重置密码、停用/启用
- 计划模板、时间窗冲突校验、已发布计划取消（未执行任务同步取消）
- 移动端定位辅助、断网草稿自动保存、独立隐患上报
- 隐患超时提示、转派（保留转派记录）、同点位重复问题关联
- 文字规则研判、规则配置/试算、现场填报规则提示
- 周报生成/快照/补充说明/导出 HTML
- 站内通知与待办（发布、待审、审核结果、隐患指派/转派/核实）
- 点位台账、检查事项，按场所类型带出检查清单
- 计划创建（草稿）→ 发布 → 生成点位任务；支持日常/专项/重大活动类型、模板载入、冲突校验、取消
- 移动端任务列表、现场记录提交（照片上传、异常描述、等级、定位辅助、草稿恢复）
- 独立隐患上报：不依赖计划直接上报，进入待指派
- 数据管理：CSV 导入点位/人员、重复与关联校验报告、记录/隐患/点位/人员导出
- 表单格式提示：编码、时间窗、关键词、导入列顺序等输入说明
- 审核工作台：通过、退回补充、提交历史版本保留、共同执行按必报人员汇总
- 隐患闭环：受理入待指派、指派/转派、处理反馈、核实关闭/退回、时限与超时、重复问题关联
- 驾驶舱：任务提交率、审核通过完成率、待办隐患、等级分布、队伍工作量、近 7 日趋势、指标下钻
- 统计分析：指标口径、点位异常分布、队伍办理量、一次审核通过率/退回/重报
- 周报：按范围生成快照、补充说明、历史版本、导出 HTML
- 通知与待办：计划发布/记录待审/审核结果/隐患指派/转派/待核实等站内通知
- 智能辅助：文字规则研判（类别/等级/命中词/版本）、地点关键词提示、分派推荐、规则配置与试算、规则回放评估（命中/漏报/误报/等级偏差）
- 对接配置：消息平台/回调配置、消息模板可编辑并实际生效、模拟连接测试
- 统一状态字典与业务编号（任务、隐患）

> 说明：基础数据管理已加入单文件离线版（`offline.html`）；Flask 服务版仍以核心闭环为主，生产级后端按开发计划单独落地。

## 与原方案的差异（原型简化）

- 单任务单执行人，未实现共同执行/必报人员汇总；时间窗为整条计划统一值
- 照片存本地 `static/uploads/`，未做压缩、缩略图与对象存储
- 身份认证、消息通道（企业微信/校园平台）、周报导出、历史数据迁移为演示占位，未接入真实平台
- 性能、并发、备份恢复、等保等非功能项不在原型范围

这些是后续按方案实施时要补齐的部分。
## AI 助手（百炼 OpenAI 兼容）

AI 助手使用阿里云百炼的 OpenAI 兼容接口，配置放在服务器环境变量中，不写入代码或 Git：

```bash
sudo nano /etc/campus-inspection.env
```

```text
DASHSCOPE_API_KEY=你的APIKey
DASHSCOPE_BASE_URL=https://dashscope.aliyuncs.com/compatible-mode/v1
DASHSCOPE_MODEL=qwen4-max
```

让 systemd 读取：

```bash
sudo systemctl edit campus
```

```ini
[Service]
EnvironmentFile=/etc/campus-inspection.env
```

```bash
sudo systemctl daemon-reload
sudo systemctl restart campus
```

安装新依赖：

```bash
/opt/campus-inspection/.venv/bin/pip install -r /opt/campus-inspection/requirements.txt
```

登录系统后点击导航栏「AI助手」或右下角「AI 助手」按钮。

第一版能力：

- 按当前角色查询任务、隐患、统计和计划；
- 巡检制度和系统操作问答；
- 负责人/管理员可用自然语言生成计划预览；
- 计划必须点击「确认发布」后才创建并下发；
- 不自动审批、不自动派单、不连接企业微信。

## 运维：清空测试业务数据

保留账号、队伍、点位、检查项和规则，只清空计划、任务、记录、隐患、通知、周报、模板和上传照片：

```bash
cd /opt/campus-inspection
.venv/bin/python manage.py reset-business --yes
```

执行前建议先停服务并备份数据库。

## 实时刷新与时间窗

- 工作台每 30 秒强制刷新一次，数据变化时轮询会更快刷新；
- 顶部「刷新」可手动刷新；
- 计划时间窗使用开始/结束时间自由选择；
- 计划日期不能早于今天，当天计划的开始时间必须晚于当前时间；
- 已超时隐患显示「已超时」，仍可继续处理，并会向处理人和负责人发送通知；
- 管理端通知只展示重要通知（例如隐患超时），不列出全部用户的普通通知；
- AI 计划预览支持继续用自然语言修改，例如“把执行人换成赵巡检”“改到下午”。

## 任务追溯与批量导入

- 三端 KPI 可进入独立任务/隐患列表页，任务行可打开任务详情，查看记录和关联隐患。
- 管理端、负责人端的员工详情可进入任务详情和计划详情，便于追溯。
- 基础数据页新增「批量导入」，支持队伍、点位、人员、检查事项、巡检规则 CSV。
- 导入先预览校验，错误可在表格中直接修改；支持下载各类型 CSV 模板。

## 真实定位

任务提交页使用浏览器原生定位：

- 手机部署必须使用 HTTPS；
- 用户需要允许浏览器定位权限；
- 定位失败会明确提示，不再生成模拟定位；
- 定位结果包含经纬度、精度和时间，保存在记录的 `location_info` 中。
