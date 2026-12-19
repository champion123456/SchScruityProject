#!/usr/bin/env python3
"""运维小工具：查看数据库占用、压缩数据库、备份、重置密码、添加用户。"""
import argparse
import os
import re
import sqlite3
import sys
import time

from app import (BASE_DIR, DB_PATH, DEFAULT_PASSWORD, app, generate_password_hash,
                 get_db, init_db, q1, run)


def with_app():
    ctx = app.app_context()
    ctx.push()
    init_db()


def db_size(path):
    total = 0
    for suffix in ("", "-wal", "-shm"):
        p = path + suffix
        if os.path.exists(p):
            total += os.path.getsize(p)
    return total


def dir_size(path):
    total = 0
    for root, _dirs, files in os.walk(path):
        for f in files:
            try:
                total += os.path.getsize(os.path.join(root, f))
            except OSError:
                pass
    return total


def human(n):
    for unit in ("B", "KB", "MB", "GB", "TB"):
        if n < 1024 or unit == "TB":
            return f"{n:.1f} {unit}"
        n /= 1024


def cmd_stats(_args):
    with_app()
    counts = {}
    for table in ("users", "teams", "points", "check_items", "plans", "tasks", "records", "hazards"):
        counts[table] = q1(f"SELECT COUNT(*) c FROM {table}")["c"]
    print(f"数据库文件: {DB_PATH}")
    print(f"数据库占用（含 WAL/SHM）: {human(db_size(DB_PATH))}")
    print(f"上传目录占用: {human(dir_size(os.path.join(BASE_DIR, 'static', 'uploads')))}")
    for k, v in counts.items():
        print(f"  {k}: {v}")


def cmd_vacuum(_args):
    with_app()
    db = get_db()
    before_main = os.path.getsize(DB_PATH) if os.path.exists(DB_PATH) else 0
    before_total = db_size(DB_PATH)
    db.execute("PRAGMA wal_checkpoint(TRUNCATE)")
    db.execute("VACUUM")
    db.execute("PRAGMA optimize")
    db.commit()
    db.execute("PRAGMA wal_checkpoint(TRUNCATE)")
    db.commit()
    after_main = os.path.getsize(DB_PATH) if os.path.exists(DB_PATH) else 0
    after_total = db_size(DB_PATH)
    print(f"数据库优化完成：主库文件 {human(before_main)} -> {human(after_main)}；"
          f"含 WAL/SHM {human(before_total)} -> {human(after_total)}")


def uploads_dir():
    return os.path.join(BASE_DIR, "static", "uploads")


def cmd_photos(_args):
    with_app()
    root = uploads_dir()
    files = [f for f in os.listdir(root) if os.path.isfile(os.path.join(root, f)) and not f.startswith(".")]
    total = sum(os.path.getsize(os.path.join(root, f)) for f in files) if files else 0
    print(f"照片数量：{len(files)}")
    print(f"占用空间：{human(total)}")
    if files:
        newest = max(files, key=lambda f: os.path.getmtime(os.path.join(root, f)))
        oldest = min(files, key=lambda f: os.path.getmtime(os.path.join(root, f)))
        print(f"最新：{newest}")
        print(f"最早：{oldest}")


def cmd_clean_orphans(args):
    with_app()
    refs = set()
    for r in get_db().execute("SELECT photo FROM records WHERE photo IS NOT NULL"):
        refs.add(r[0])
    hazard_cols = {row[1] for row in get_db().execute("PRAGMA table_info(hazards)").fetchall()}
    for row in get_db().execute("SELECT feedback_photo FROM hazards"):
        if row[0]:
            refs.add(row[0])
    if "report_photo" in hazard_cols:
        for row in get_db().execute("SELECT report_photo FROM hazards WHERE report_photo IS NOT NULL"):
            refs.add(row[0])
    root = uploads_dir()
    cutoff = time.time() - args.days * 86400
    orphans = []
    for f in os.listdir(root):
        p = os.path.join(root, f)
        if not os.path.isfile(p) or f.startswith("."):
            continue
        if f in refs:
            continue
        if os.path.getmtime(p) > cutoff:
            continue
        orphans.append((f, os.path.getsize(p)))
    total = sum(s for _f, s in orphans)
    print(f"孤立照片：{len(orphans)} 个，合计 {human(total)}（未被记录/隐患引用且超过 {args.days} 天）")
    if not args.delete:
        print("当前为预演，未删除；确认后加 --delete 执行删除。")
        return
    for f, _s in orphans:
        try:
            os.remove(os.path.join(root, f))
        except OSError:
            pass
    print("已删除孤立照片。")


def cmd_backup(args):
    with_app()
    dst = args.path or os.path.join(BASE_DIR, "backups", "prototype-backup.db")
    os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True)
    src = sqlite3.connect(DB_PATH)
    out = sqlite3.connect(dst)
    try:
        src.backup(out)
    finally:
        out.close()
        src.close()
    print(f"已备份到 {dst}（{human(os.path.getsize(dst))}）")


def cmd_reset_password(args):
    with_app()
    user = q1("SELECT * FROM users WHERE username=?", (args.username,))
    if not user:
        print(f"用户不存在：{args.username}")
        sys.exit(1)
    password = args.password or DEFAULT_PASSWORD
    run("UPDATE users SET password_hash=?, must_change_password=0 WHERE id=?",
        (generate_password_hash(password), user["id"]))
    print(f"已重置 {args.username} 的密码。")
    if not args.password:
        print(f"新密码：{DEFAULT_PASSWORD}")


def cmd_reset_all(args):
    with_app()
    password = args.password or DEFAULT_PASSWORD
    count = q1("SELECT COUNT(*) c FROM users")["c"]
    run("UPDATE users SET password_hash=?, must_change_password=0",
        (generate_password_hash(password),))
    print(f"已重置 {count} 个账号的密码为：{password}")


def cmd_reset_business(args):
    with_app()
    if not args.yes:
        print("这会清空计划、任务、记录、隐患、通知、周报和模板，但保留账号、队伍、点位、规则。")
        print("确认后加 --yes 执行。")
        return
    db = get_db()
    for table in ("notifications", "assistant_logs", "hazards", "records",
                  "tasks", "plans", "reports", "plan_templates"):
        db.execute("DELETE FROM " + table)
    db.commit()
    root = uploads_dir()
    removed = 0
    for name in os.listdir(root):
        path = os.path.join(root, name)
        if os.path.isfile(path) and not name.startswith("."):
            try:
                os.remove(path)
                removed += 1
            except OSError:
                pass
    print("计划、任务、记录、隐患、通知、周报、模板已清空。")
    print("已删除照片：%s 个。账号、队伍、点位、规则保留。" % removed)


def cmd_create_user(args):
    with_app()
    if not args.username or not re.fullmatch(r"[A-Za-z0-9_.-]{3,32}", args.username):
        print("用户名需为 3-32 位英文、数字、下划线、点或短横线")
        sys.exit(1)
    if q1("SELECT id FROM users WHERE username=?", (args.username,)):
        print(f"用户名已存在：{args.username}")
        sys.exit(1)
    team_id = None
    if args.role != "admin":
        if not args.team:
            print("非管理员必须指定队伍编码，例如 T01")
            sys.exit(1)
        team = q1("SELECT * FROM teams WHERE code=?", (args.team,))
        if not team:
            print(f"队伍不存在：{args.team}")
            sys.exit(1)
        team_id = team["id"]
    password = args.password or DEFAULT_PASSWORD
    run("INSERT INTO users(username,name,role,team_id,post,password_hash,must_change_password) "
        "VALUES(?,?,?,?,?,?,0)",
        (args.username, args.name, args.role, team_id, args.post or "", generate_password_hash(password)))
    print(f"已创建用户 {args.username}（{args.name} / {args.role}），初始密码：{password}")


def main():
    parser = argparse.ArgumentParser(description="校园巡检系统运维工具")
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("stats", help="查看数据库和上传目录占用")
    p.set_defaults(func=cmd_stats)

    p = sub.add_parser("vacuum", help="压缩数据库、回收磁盘空间")
    p.set_defaults(func=cmd_vacuum)

    p = sub.add_parser("backup", help="备份数据库")
    p.add_argument("path", nargs="?", help="备份文件路径")
    p.set_defaults(func=cmd_backup)

    p = sub.add_parser("reset-password", help="重置指定用户密码")
    p.add_argument("username")
    p.add_argument("password", nargs="?")
    p.set_defaults(func=cmd_reset_password)

    p = sub.add_parser("reset-all-passwords", help="重置全部用户密码")
    p.add_argument("password", nargs="?")
    p.set_defaults(func=cmd_reset_all)

    p = sub.add_parser("reset-business", help="清空计划、任务、记录、隐患等业务数据")
    p.add_argument("--yes", action="store_true", help="确认执行")
    p.set_defaults(func=cmd_reset_business)

    p = sub.add_parser("create-user", help="创建用户")
    p.add_argument("username", help="英文登录名，如 inspector4")
    p.add_argument("name", help="姓名，如 孙巡检")
    p.add_argument("role", choices=["admin", "manager", "inspector"])
    p.add_argument("--team", help="队伍编码，如 T01")
    p.add_argument("--post", help="岗位")
    p.add_argument("--password", help="初始密码，默认使用 DEFAULT_PASSWORD")
    p.set_defaults(func=cmd_create_user)

    p = sub.add_parser("photos", help="查看照片数量和占用")
    p.set_defaults(func=cmd_photos)

    p = sub.add_parser("clean-orphan-photos", help="清理未被引用的旧照片")
    p.add_argument("--days", type=int, default=1)
    p.add_argument("--delete", action="store_true")
    p.set_defaults(func=cmd_clean_orphans)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
