# 部署补充说明

## Nginx + HTTPS

1. 把 `nginx.conf.example` 复制到 `/etc/nginx/sites-available/campus`，改 `server_name`；
2. 软链到 `sites-enabled` 并 `nginx -t && systemctl reload nginx`；
3. 用 certbot 申请证书：

```bash
apt install -y certbot python3-certbot-nginx
certbot --nginx -d your-domain.example.com
```

4. HTTPS 正常后，在 systemd 里加 `Environment=COOKIE_SECURE=1`，并重启；
5. 安全组只保留 80/443，关闭 5000 对公网开放。

## 安全组

- `0.0.0.0/0` 表示允许**整个互联网**访问该端口；
- 测试完把 5000 的授权对象改成你办公/家里的公网 IP，或直接关闭 5000，只让 Nginx 在本机访问 `127.0.0.1:5000`。

## 照片

- 上传时已自动压缩到最长边 1600px、JPEG 质量 82；
- `manage.py photos` 查看数量与占用；
- `manage.py clean-orphan-photos` 预演清理未被引用的旧照片，加 `--delete` 执行；
- 长期按方案保留 1 年，过期数据归档后再清理。
