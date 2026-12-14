# 企业微信接入流程（H5 自建应用）

## 一、注册与准备

1. 打开 https://work.weixin.qq.com ，注册企业（学校主体），完成管理员实名认证。
2. 企业信息 → 记录 **CorpId（企业ID）**。
3. 应用管理 → 自建 → 创建应用：
   - 应用名称：校园安全智能巡检
   - 应用 Logo、可见范围（先选测试部门）
   - 创建后记录 **AgentId** 和 **Secret**
4. 应用 → 网页授权及 JS-SDK：
   - 设置可信域名：例如 `inspect.school.edu.cn`
   - 按提示上传域名校验文件
5. 服务器准备：
   - 公网或校内可访问的 **HTTPS 域名**（大陆域名需 ICP 备案）
   - 服务器出站放行 `qyapi.weixin.qq.com`、`open.weixin.qq.com`
   - Nginx 反代到 `127.0.0.1:5000`

## 二、OAuth 登录流程

```text
手机企业微信
  → 打开应用主页 https://inspect.school.edu.cn/wecom/login
  → 302 到 open.weixin.qq.com OAuth
  → 用户授权后回调 /wecom/callback?code=...&state=...
  → 服务器用 CorpId + Secret 换 access_token
  → 用 code 换 UserId
  → 按 UserId 绑定系统账号
  → 建立会话，进入对应工作台
```

服务端需要：

- `/wecom/login`：生成 state 存 session，跳转授权页；
- `/wecom/callback`：校验 state，调 `gettoken`、`getuserinfo`，绑定用户；
- 缓存 access_token（有效期约 2 小时）；
- 未绑定用户提示“请联系管理员绑定”；
- 企业微信不可用时保留用户名密码登录作为兜底。

## 三、用户绑定

- 用户表增加 `wecom_userid` 字段；
- 管理员在「用户」页面填写成员的 UserId；
- 或直接让系统用户名等于企业微信 UserId（不推荐中文姓名）；
- 离职/调岗在企业微信侧停用后，应用不可见，系统账号可同步停用。

## 四、拉真实用户测试

1. 企业微信管理后台 → 通讯录 → 添加成员：
   - 手工添加测试人员（姓名、手机号、部门）
   - 或 Excel 批量导入
   - 或从学校已有通讯录同步
2. 新建部门「巡检测试组」，把测试人员放进去；
3. 应用 → 可见范围 → 只选「巡检测试组」；
4. 成员用手机号登录企业微信，进入工作台 → 校园安全智能巡检；
5. 首次进入如提示未绑定，管理员在系统「用户」里绑定其 UserId；
6. 分别用管理员、负责人、巡检员账号测试完整闭环。

## 五、内网部署注意

- 企业微信 OAuth 必须能访问微信服务器；完全物理隔离网络不可用；
- 若仅校内访问，手机连校园 Wi-Fi 访问内网 HTTPS 域名；
- 校外访问需企业微信内网代理或学校 VPN；
- 证书必须是手机信任的 HTTPS 证书，自签证书通常不行；
- 业务数据不要传给微信，只交换身份。

## 六、需要提供的信息

接入代码前需要：CorpId、AgentId、Secret、可信域名、HTTPS 证书、测试成员名单。
