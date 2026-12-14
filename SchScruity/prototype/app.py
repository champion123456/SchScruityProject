import datetime
import hashlib
import json
import os
import re
import secrets
import sqlite3
import threading
import time
import uuid
from functools import wraps
from urllib.parse import urlparse

from flask import (Flask, abort, flash, g, redirect, render_template, request,
                   session, url_for)
from werkzeug.security import check_password_hash, generate_password_hash

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
DB_PATH = os.environ.get("DB_PATH") or os.path.join(BASE_DIR, "prototype.db")
UPLOAD_DIR = os.path.join(BASE_DIR, "static", "uploads")
os.makedirs(UPLOAD_DIR, exist_ok=True)

def load_secret_key():
    env_key = os.environ.get("PROTOTYPE_SECRET")
    if env_key:
        return env_key
    key_path = os.path.join(BASE_DIR, ".secret_key")
    if os.path.exists(key_path):
        with open(key_path, "r", encoding="utf-8") as fh:
            key = fh.read().strip()
            if key:
                return key
    key = secrets.token_hex(32)
    with open(key_path, "w", encoding="utf-8") as fh:
        fh.write(key)
    try:
        os.chmod(key_path, 0o600)
    except OSError:
        pass
    return key


app = Flask(__name__)
app.secret_key = load_secret_key()
app.config.update(
    SESSION_COOKIE_HTTPONLY=True,
    SESSION_COOKIE_SAMESITE="Lax",
    MAX_CONTENT_LENGTH=10 * 1024 * 1024,
)
if os.environ.get("COOKIE_SECURE") == "1":
    app.config["SESSION_COOKIE_SECURE"] = True

DEFAULT_PASSWORD = os.environ.get("DEFAULT_PASSWORD", "Campus@123")
PASSWORD_METHOD = os.environ.get("PASSWORD_HASH_METHOD", "scrypt")
SESSION_TTL_HOURS = int(os.environ.get("SESSION_TTL_HOURS", "12"))


def hash_password(password):
    return generate_password_hash(password, method=PASSWORD_METHOD)


DUMMY_HASH = hash_password("not-a-real-password")
LOGIN_ATTEMPTS = {}
LOGIN_LOCK = threading.Lock()
LOGIN_WINDOW = 300
LOGIN_MAX_FAILS = 5

TASK_STATUS = {"pending": "待执行", "overdue": "未完成", "submitted": "待审核",
               "need_supplement": "需补充", "approved": "已通过", "cancelled": "已取消"}
HAZARD_STATUS = {"pending_assign": "待指派", "processing": "处理中",
                 "pending_verify": "待核实", "closed": "已关闭"}
LEVEL = {"urgent": "紧急", "major": "较重", "normal": "一般"}
PLAN_TYPE = {"daily": "日常巡检", "special": "专项检查",
             "activity": "重大活动", "temp": "临时巡检"}
RESULT = {"normal": "正常", "abnormal": "异常"}
ROLE = {"admin": "管理员", "manager": "巡检负责人", "inspector": "巡检员"}

LEVEL_HOURS = {"urgent": 1, "major": 4, "normal": 24}

DEFAULT_RULES = [
    ("消防通道", "消防通道,通道,堆物,堵塞,上锁", "major", "立即清理通道堆物并拍照反馈"),
    ("设施破损", "破损,损坏,失灵,故障,缺失", "normal", "登记设施损坏并联系维修"),
    ("道路秩序", "违停,拥堵,占道,车辆,乱停", "normal", "疏导车辆并记录现场情况"),
    ("环境卫生", "垃圾,异味,积水,脏乱,污水", "normal", "通知保洁处理并复查"),
    ("门禁安全", "后门,未锁,门禁,敞开,随意进入", "major", "立即锁闭并核查通行记录"),
]


def now_str():
    return datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")


def today_str():
    return datetime.date.today().isoformat()


def parse_window(value):
    import re as _re
    m = _re.fullmatch(r"(\d{1,2}):(\d{2})-(\d{1,2}):(\d{2})", (value or "").strip())
    if not m:
        return None
    h1, m1, h2, m2 = map(int, m.groups())
    if h1 > 23 or h2 > 23 or m1 > 59 or m2 > 59:
        return None
    return h1 * 60 + m1, h2 * 60 + m2


def is_overdue(h):
    if not h or h.get("status") == "closed" or not h.get("due_at"):
        return False
    return h["due_at"] < datetime.datetime.now().strftime("%Y-%m-%d %H:%M")


LAST_OVERDUE_CHECK = 0.0


def mark_overdue_tasks():
    now = datetime.datetime.now()
    today = now.strftime("%Y-%m-%d")
    rows = q("SELECT t.id, t.window, p.plan_date FROM tasks t "
             "JOIN plans p ON t.plan_id=p.id "
             "WHERE t.status='pending' AND p.status='published' AND p.plan_date<=?",
             (today,))
    for r in rows:
        over = r["plan_date"] < today
        if r["plan_date"] == today:
            win = parse_window(r["window"])
            if win and now.hour * 60 + now.minute > win[1]:
                over = True
        if over:
            run("UPDATE tasks SET status='overdue' WHERE id=? AND status='pending'", (r["id"],))


def windows_overlap(a, b):
    x, y = parse_window(a), parse_window(b)
    if not x or not y:
        return False
    return x[0] < y[1] and y[0] < x[1]


# ---------------------------------------------------------------------------
# 数据库
# ---------------------------------------------------------------------------
def get_db():
    if "db" not in g:
        # timeout 让写锁等待而不是立即抛 database is locked
        g.db = sqlite3.connect(DB_PATH, timeout=30)
        g.db.row_factory = sqlite3.Row
        g.db.execute("PRAGMA foreign_keys = ON")
        g.db.execute("PRAGMA busy_timeout = 15000")
        g.db.execute("PRAGMA synchronous = NORMAL")
    return g.db


@app.teardown_appcontext
def close_db(_exc):
    db = g.pop("db", None)
    if db is not None:
        db.close()


@app.before_request
def security_guard():
    if request.endpoint == "static":
        return None
    global LAST_OVERDUE_CHECK
    if time.time() - LAST_OVERDUE_CHECK > 60:
        LAST_OVERDUE_CHECK = time.time()
        try:
            mark_overdue_tasks()
        except sqlite3.DatabaseError:
            pass
    if request.method == "POST":
        host = request.host
        origin = request.headers.get("Origin")
        referer = request.headers.get("Referer")
        if origin and urlparse(origin).netloc != host:
            abort(403)
        if not origin and referer and urlparse(referer).netloc != host:
            abort(403)
    return None


@app.after_request
def security_headers(response):
    response.headers.setdefault("X-Content-Type-Options", "nosniff")
    response.headers.setdefault("X-Frame-Options", "SAMEORIGIN")
    response.headers.setdefault("Referrer-Policy", "same-origin")
    response.headers.setdefault("Permissions-Policy", "geolocation=(self)")
    return response


def q(sql, args=()):
    cur = get_db().execute(sql, args)
    return [dict(r) for r in cur.fetchall()]


def q1(sql, args=()):
    cur = get_db().execute(sql, args)
    row = cur.fetchone()
    return dict(row) if row else None


def run(sql, args=(), retries=3):
    for attempt in range(retries):
        db = get_db()
        try:
            cur = db.execute(sql, args)
            db.commit()
            return cur.lastrowid
        except sqlite3.OperationalError as exc:
            db.rollback()
            if "locked" in str(exc).lower() and attempt < retries - 1:
                time.sleep(0.05 * (attempt + 1))
                continue
            raise


SCHEMA = """
CREATE TABLE IF NOT EXISTS teams (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT UNIQUE, name TEXT, duty TEXT, active INTEGER DEFAULT 1
);
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT, name TEXT, role TEXT, team_id INTEGER, post TEXT, active INTEGER DEFAULT 1,
    password_hash TEXT, must_change_password INTEGER DEFAULT 0
);
CREATE TABLE IF NOT EXISTS points (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT UNIQUE, name TEXT, area TEXT, ptype TEXT,
    location TEXT, team_id INTEGER, active INTEGER DEFAULT 1
);
CREATE TABLE IF NOT EXISTS check_items (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    ptype TEXT, name TEXT, normal_std TEXT, abnormal_hint TEXT,
    photo_required INTEGER DEFAULT 1
);
CREATE TABLE IF NOT EXISTS plans (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT, plan_date TEXT, ptype TEXT, team_id INTEGER,
    status TEXT DEFAULT 'draft', activity TEXT, cancel_reason TEXT,
    created_by INTEGER, created_at TEXT
);
CREATE TABLE IF NOT EXISTS plan_templates (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT, ptype TEXT, team_id INTEGER, assignee_id INTEGER,
    point_ids TEXT, window TEXT, created_by INTEGER, created_at TEXT
);
CREATE TABLE IF NOT EXISTS tasks (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    plan_id INTEGER, point_id INTEGER, assignee_id INTEGER,
    seq INTEGER, window TEXT, status TEXT DEFAULT 'pending',
    checklist TEXT
);
CREATE TABLE IF NOT EXISTS records (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    task_id INTEGER, point_id INTEGER, submitter_id INTEGER,
    result TEXT, description TEXT, level TEXT, photo TEXT,
    status TEXT DEFAULT 'submitted',
    reviewer_id INTEGER, review_comment TEXT, created_at TEXT, reviewed_at TEXT,
    location_info TEXT, rule_result TEXT
);
CREATE TABLE IF NOT EXISTS rules (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    category TEXT, keywords TEXT, level TEXT, tip TEXT,
    version TEXT DEFAULT 'v1', active INTEGER DEFAULT 1
);
CREATE TABLE IF NOT EXISTS reports (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    start_date TEXT, end_date TEXT, generated_at TEXT,
    generated_by INTEGER, note TEXT, snapshot TEXT
);
CREATE TABLE IF NOT EXISTS notifications (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    to_user INTEGER, type TEXT, title TEXT, body TEXT,
    biz_type TEXT, biz_id INTEGER, created_at TEXT, read INTEGER DEFAULT 0
);
CREATE TABLE IF NOT EXISTS sessions (
    token_hash TEXT PRIMARY KEY,
    user_id INTEGER,
    created_at TEXT,
    expires_at TEXT,
    last_seen TEXT
);

CREATE TABLE IF NOT EXISTS hazards (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    record_id INTEGER, reporter_id INTEGER, point_id INTEGER, description TEXT,
    hazard_no TEXT, level TEXT, status TEXT DEFAULT 'pending_assign',
    assignee_id INTEGER, assign_note TEXT, due_at TEXT,
    feedback TEXT, feedback_photo TEXT, feedback_at TEXT,
    verify_result TEXT, close_result TEXT, closed_at TEXT, created_at TEXT,
    report_photo TEXT, transfers TEXT, related_ids TEXT
);
"""


def migrate_schema(db):
    team_cols = {row[1] for row in db.execute("PRAGMA table_info(teams)").fetchall()}
    if "active" not in team_cols:
        db.execute("ALTER TABLE teams ADD COLUMN active INTEGER DEFAULT 1")
    rec_cols = {row[1] for row in db.execute("PRAGMA table_info(records)").fetchall()}
    if "location_info" not in rec_cols:
        db.execute("ALTER TABLE records ADD COLUMN location_info TEXT")
    if "rule_result" not in rec_cols:
        db.execute("ALTER TABLE records ADD COLUMN rule_result TEXT")
    hz_cols = {row[1] for row in db.execute("PRAGMA table_info(hazards)").fetchall()}
    for col, typ in (("reporter_id", "INTEGER"), ("report_photo", "TEXT"),
                     ("transfers", "TEXT"), ("related_ids", "TEXT"),
                     ("hazard_no", "TEXT")):
        if col not in hz_cols:
            db.execute(f"ALTER TABLE hazards ADD COLUMN {col} {typ}")
    rows = db.execute("SELECT id, created_at FROM hazards "
                      "WHERE hazard_no IS NULL OR hazard_no='' ORDER BY id").fetchall()
    daily = {}
    for hid, created in rows:
        day = (created or now_str())[:10].replace("-", "")
        daily[day] = daily.get(day, 0) + 1
        db.execute("UPDATE hazards SET hazard_no=? WHERE id=?",
                   (day + f"{daily[day]:03d}", hid))
    try:
        db.execute("CREATE UNIQUE INDEX IF NOT EXISTS uq_hazards_no ON hazards(hazard_no)")
    except sqlite3.DatabaseError:
        pass
    plan_cols = {row[1] for row in db.execute("PRAGMA table_info(plans)").fetchall()}
    if "cancel_reason" not in plan_cols:
        db.execute("ALTER TABLE plans ADD COLUMN cancel_reason TEXT")
    db.execute("""CREATE TABLE IF NOT EXISTS sessions (
        token_hash TEXT PRIMARY KEY,
        user_id INTEGER,
        created_at TEXT,
        expires_at TEXT,
        last_seen TEXT
    )""")
    db.execute("DELETE FROM sessions WHERE expires_at < ?", (now_str(),))
    db.execute("""CREATE TABLE IF NOT EXISTS plan_templates (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        name TEXT, ptype TEXT, team_id INTEGER, assignee_id INTEGER,
        point_ids TEXT, window TEXT, created_by INTEGER, created_at TEXT
    )""")
    cols = {row[1] for row in db.execute("PRAGMA table_info(users)").fetchall()}
    if "username" not in cols:
        db.execute("ALTER TABLE users ADD COLUMN username TEXT")
    if "password_hash" not in cols:
        db.execute("ALTER TABLE users ADD COLUMN password_hash TEXT")
    if "must_change_password" not in cols:
        db.execute("ALTER TABLE users ADD COLUMN must_change_password INTEGER DEFAULT 0")
    name_map = {"张管理":"admin", "李负责":"manager1", "陈负责":"manager2",
                "王巡检":"inspector1", "赵巡检":"inspector2", "刘巡检":"inspector3"}
    rows = db.execute("SELECT id, name, username FROM users").fetchall()
    used = set()
    for uid, name, username in rows:
        candidate = (username or "").strip()
        if not candidate:
            candidate = name_map.get(name, "user%d" % uid)
        base = candidate
        n = 1
        while candidate in used:
            n += 1
            candidate = base + str(n)
        used.add(candidate)
        if candidate != username:
            db.execute("UPDATE users SET username=? WHERE id=?", (candidate, uid))
    db.execute("UPDATE users SET must_change_password=0")
    missing = db.execute("SELECT id FROM users WHERE password_hash IS NULL OR password_hash=''").fetchall()
    if missing:
        hashed = hash_password(DEFAULT_PASSWORD)
        db.execute("UPDATE users SET password_hash=? WHERE password_hash IS NULL OR password_hash=''", (hashed,))
    try:
        db.execute("CREATE UNIQUE INDEX IF NOT EXISTS uq_users_username ON users(username)")
    except sqlite3.DatabaseError:
        pass
    try:
        db.execute("CREATE UNIQUE INDEX IF NOT EXISTS uq_records_active "
                   "ON records(task_id, submitter_id) WHERE status != 'rejected'")
    except sqlite3.DatabaseError:
        pass
    db.commit()


def init_db():
    db = get_db()
    # WAL：读不阻塞写、写不阻塞读，写与写之间由 busy_timeout 排队
    db.execute("PRAGMA journal_mode = WAL")
    try:
        db.execute("PRAGMA auto_vacuum = INCREMENTAL")
    except sqlite3.DatabaseError:
        pass
    db.executescript(SCHEMA)
    db.commit()
    migrate_schema(db)
    db.execute("PRAGMA optimize")
    if not q1("SELECT id FROM rules LIMIT 1"):
        for category, keywords, level, tip in DEFAULT_RULES:
            db.execute("INSERT INTO rules(category,keywords,level,tip,version,active) "
                       "VALUES(?,?,?,?, 'v1', 1)", (category, keywords, level, tip))
        db.commit()
    if q1("SELECT id FROM users LIMIT 1"):
        return
    seed()


def seed():
    teams = [
        ("T01", "校园安全巡查一队", "教学区、生活区日常巡检"),
        ("T02", "后勤保障巡查队", "出入口、设施专项巡查"),
    ]
    for code, name, duty in teams:
        run("INSERT INTO teams(code,name,duty) VALUES(?,?,?)", (code, name, duty))

    users = [
        ("admin", "张管理", "admin", None, "安全保卫处"),
        ("manager1", "李负责", "manager", 1, "巡查一队负责人"),
        ("inspector1", "王巡检", "inspector", 1, "巡查队员"),
        ("inspector2", "赵巡检", "inspector", 1, "巡查队员"),
        ("manager2", "陈负责", "manager", 2, "后勤巡查负责人"),
        ("inspector3", "刘巡检", "inspector", 2, "后勤巡查队员"),
    ]
    for username, name, role, team_id, post in users:
        run("INSERT INTO users(username,name,role,team_id,post,password_hash,must_change_password) "
            "VALUES(?,?,?,?,?,?,0)",
            (username, name, role, team_id, post, hash_password(DEFAULT_PASSWORD)))

    points = [
        ("P001", "教学楼A-1F消防通道", "教学区", "教学楼", "A栋一层东侧通道", 1),
        ("P002", "第一食堂后门", "生活区", "食堂", "食堂后侧员工通道", 1),
        ("P003", "图书馆大厅", "教学区", "图书馆", "图书馆一层大厅", 1),
        ("P004", "北校门", "出入口", "校门", "校园北侧主入口", 2),
    ]
    for code, name, area, ptype, loc, team in points:
        run("INSERT INTO points(code,name,area,ptype,location,team_id) VALUES(?,?,?,?,?,?)",
            (code, name, area, ptype, loc, team))

    items = [
        ("教学楼", "消防通道是否畅通", "通道无堆物、无锁闭", "通道堆放杂物或上锁", 1),
        ("教学楼", "应急照明是否完好", "指示灯常亮、可正常启用", "指示灯损坏或不亮", 1),
        ("食堂", "后门是否按规定锁闭", "非作业时段保持锁闭", "后门敞开或未锁", 1),
        ("食堂", "燃气阀门状态", "阀门关闭、无泄漏异味", "阀门未关或有异味", 1),
        ("图书馆", "大厅通行秩序", "通道畅通、无占道", "占道摆摊或堆放", 1),
        ("图书馆", "消防设施是否完好", "灭火器、消火栓完好", "设施缺失或损坏", 1),
        ("校门", "门禁运行状态", "门禁正常、记录可查", "门禁故障或常开", 1),
        ("校门", "车辆通行秩序", "车辆有序通行", "车辆拥堵或违停", 1),
    ]
    for ptype, name, normal, hint, photo in items:
        run("INSERT INTO check_items(ptype,name,normal_std,abnormal_hint,photo_required) "
            "VALUES(?,?,?,?,?)", (ptype, name, normal, hint, photo))

    plan_id = run(
        "INSERT INTO plans(name,plan_date,ptype,team_id,status,created_by,created_at) "
        "VALUES(?,?,?,?,?,?,?)",
        ("今日日常巡检", today_str(), "daily", 1, "published", 2, now_str()))
    task_defs = [
        (1, 3, 1, "08:30-09:30", 1, "教学楼"),
        (2, 3, 2, "09:40-10:40", 2, "食堂"),
        (3, 3, 3, "10:50-11:50", 3, "图书馆"),
    ]
    for point_id, assignee, seq, window, _order, ptype in task_defs:
        checklist = "；".join(
            x["name"] for x in q("SELECT name FROM check_items WHERE ptype=?", (ptype,)))
        run("INSERT INTO tasks(plan_id,point_id,assignee_id,seq,window,status,checklist) "
            "VALUES(?,?,?,?,?,?,?)",
            (plan_id, point_id, assignee, seq, window, "pending", checklist))



# ---------------------------------------------------------------------------
# 登录与上下文
# ---------------------------------------------------------------------------
def token_hash(token):
    return hashlib.sha256((token or "").encode("utf-8")).hexdigest()


def create_session(user_id):
    token = secrets.token_urlsafe(32)
    now = datetime.datetime.now()
    expires = (now + datetime.timedelta(hours=SESSION_TTL_HOURS)).strftime("%Y-%m-%d %H:%M:%S")
    run("INSERT INTO sessions(token_hash,user_id,created_at,expires_at,last_seen) "
        "VALUES(?,?,?,?,?)",
        (token_hash(token), user_id, now_str(), expires, now_str()))
    return token


def delete_user_sessions(user_id):
    run("DELETE FROM sessions WHERE user_id=?", (user_id,))


def current_user():
    token = session.get("st")
    if not token:
        return None
    row = q1("SELECT u.*, t.name AS team_name, s.expires_at, s.token_hash "
             "FROM sessions s JOIN users u ON s.user_id=u.id "
             "LEFT JOIN teams t ON u.team_id=t.id "
             "WHERE s.token_hash=? AND u.active=1", (token_hash(token),))
    if not row:
        session.clear()
        return None
    if row["expires_at"] < now_str():
        run("DELETE FROM sessions WHERE token_hash=?", (row["token_hash"],))
        session.clear()
        return None
    return row


@app.context_processor
def inject_globals():
    u = current_user()
    return {
        "user": u,
        "unread_notices": unread_count(u["id"]) if u else 0,
        "TASK_STATUS": TASK_STATUS,
        "HAZARD_STATUS": HAZARD_STATUS,
        "LEVEL": LEVEL,
        "PLAN_TYPE": PLAN_TYPE,
        "RESULT": RESULT,
        "ROLE": ROLE,
        "today": today_str(),
        "now_text": now_str(),
    }


def login_required(*roles):
    def deco(fn):
        @wraps(fn)
        def wrapper(*args, **kwargs):
            u = current_user()
            if not u:
                return redirect(url_for("login"))
            if roles and u["role"] not in roles:
                abort(403)
            return fn(*args, **kwargs)
        return wrapper
    return deco


def _login_key(username):
    return ((request.remote_addr or "") + "|" + (username or "").lower())


def _login_blocked(key):
    now = time.time()
    with LOGIN_LOCK:
        attempts = [t for t in LOGIN_ATTEMPTS.get(key, []) if now - t < LOGIN_WINDOW]
        LOGIN_ATTEMPTS[key] = attempts
        return len(attempts) >= LOGIN_MAX_FAILS


def _login_failed(key):
    with LOGIN_LOCK:
        LOGIN_ATTEMPTS.setdefault(key, []).append(time.time())


def _login_ok(key):
    with LOGIN_LOCK:
        LOGIN_ATTEMPTS.pop(key, None)


@app.route("/login", methods=["GET", "POST"])
def login():
    if request.method == "POST":
        username = request.form.get("username", "").strip()
        password = request.form.get("password", "")
        key = _login_key(username)
        if _login_blocked(key):
            flash("尝试次数过多，请 5 分钟后再试")
            return redirect(url_for("login"))
        u = q1("SELECT * FROM users WHERE username=? AND active=1", (username,))
        stored = u["password_hash"] if u and u["password_hash"] else DUMMY_HASH
        if not username or not check_password_hash(stored, password):
            _login_failed(key)
            flash("用户名或密码错误")
            return redirect(url_for("login"))
        _login_ok(key)
        session.clear()
        session["st"] = create_session(u["id"])
        session.permanent = False
        return redirect(url_for("home"))
    if current_user():
        return redirect(url_for("home"))
    return render_template("login.html")


@app.route("/logout")
def logout():
    token = session.get("st")
    if token:
        run("DELETE FROM sessions WHERE token_hash=?", (token_hash(token),))
    session.clear()
    return redirect(url_for("login"))


@app.route("/password", methods=["GET", "POST"])
@login_required("admin", "manager", "inspector")
def change_password():
    u = current_user()
    if request.method == "POST":
        current = request.form.get("current_password", "")
        new = request.form.get("new_password", "")
        confirm = request.form.get("confirm_password", "")
        if not check_password_hash(u["password_hash"] or DUMMY_HASH, current):
            flash("当前密码不正确")
        elif len(new) < 8:
            flash("新密码至少 8 位")
        elif new != confirm:
            flash("两次输入的新密码不一致")
        elif new == current:
            flash("新密码不能与当前密码相同")
        else:
            run("UPDATE users SET password_hash=?, must_change_password=0 WHERE id=?",
                (hash_password(new), u["id"]))
            delete_user_sessions(u["id"])
            session.clear()
            flash("密码已修改，请重新登录")
            return redirect(url_for("login"))
    return render_template("password.html", forced=False)


@app.route("/")
def home():
    u = current_user()
    if not u:
        return redirect(url_for("login"))
    return redirect(url_for({"admin": "admin_dashboard",
                             "manager": "manager_home",
                             "inspector": "inspector_home"}[u["role"]]))


# ---------------------------------------------------------------------------
# 通用工具
# ---------------------------------------------------------------------------
def save_photo(file_storage):
    if not file_storage or not file_storage.filename:
        return None
    ext = os.path.splitext(file_storage.filename)[1].lower()
    if ext not in (".jpg", ".jpeg", ".png", ".webp", ".gif"):
        return None
    try:
        from PIL import Image, ImageOps
        Image.MAX_IMAGE_PIXELS = 20_000_000
        img = Image.open(file_storage.stream)
        img = ImageOps.exif_transpose(img)
        img.thumbnail((1600, 1600))
        if img.mode == "P":
            img = img.convert("RGBA")
        if img.mode in ("RGBA", "LA"):
            bg = Image.new("RGB", img.size, (255, 255, 255))
            bg.paste(img, mask=img.split()[-1])
            img = bg
        elif img.mode not in ("RGB", "L"):
            img = img.convert("RGB")
        name = f"{uuid.uuid4().hex}.jpg"
        img.save(os.path.join(UPLOAD_DIR, name), "JPEG", quality=82, optimize=True)
        return name
    except Exception:
        try:
            file_storage.stream.seek(0)
        except Exception:
            pass
        name = f"{uuid.uuid4().hex}{ext}"
        file_storage.save(os.path.join(UPLOAD_DIR, name))
        return name


def latest_record(task_id):
    return q1("SELECT r.*, u.name AS submitter_name FROM records r "
              "LEFT JOIN users u ON r.submitter_id=u.id "
              "WHERE r.task_id=? ORDER BY r.id DESC LIMIT 1", (task_id,))


def scope_team(u):
    return u["team_id"] if u["role"] == "manager" else None


def get_task(task_id):
    return q1(
        "SELECT t.*, p.name AS plan_name, p.plan_date, p.ptype, p.team_id, "
        "p.activity, pt.name AS point_name, pt.code AS point_code, "
        "pt.area, pt.location, u.name AS assignee_name "
        "FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN points pt ON t.point_id=pt.id "
        "LEFT JOIN users u ON t.assignee_id=u.id WHERE t.id=?", (task_id,))


def get_hazard(hazard_id):
    return q1(
        "SELECT h.*, pt.name AS point_name, pt.code AS point_code, pt.area, "
        "pt.team_id, u.name AS assignee_name, r.task_id, r.submitter_id, "
        "su.name AS submitter_name, rp.name AS reporter_name "
        "FROM hazards h JOIN points pt ON h.point_id=pt.id "
        "LEFT JOIN users u ON h.assignee_id=u.id "
        "LEFT JOIN records r ON h.record_id=r.id "
        "LEFT JOIN users su ON r.submitter_id=su.id "
        "LEFT JOIN users rp ON h.reporter_id=rp.id WHERE h.id=?", (hazard_id,))


def can_manage_task(u, task):
    return u["role"] == "admin" or (
        u["role"] == "manager" and task["team_id"] == u["team_id"])


# ---------------------------------------------------------------------------
# 管理端
# ---------------------------------------------------------------------------
def metrics(start, end, team_id=None):
    tasks = q(
        "SELECT t.id, t.status FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "WHERE p.status='published' AND p.plan_date BETWEEN ? AND ? "
        "AND (? IS NULL OR p.team_id=?)", (start, end, team_id, team_id))
    total = len(tasks)
    submitted = sum(1 for t in tasks if t["status"] in
                    ("submitted", "need_supplement", "approved"))
    approved = sum(1 for t in tasks if t["status"] == "approved")
    hazards = q("SELECT h.* FROM hazards h JOIN points pt ON h.point_id=pt.id "
                "WHERE substr(h.created_at,1,10) BETWEEN ? AND ? "
                "AND (? IS NULL OR pt.team_id=?)", (start, end, team_id, team_id))
    closed = q("SELECT h.* FROM hazards h JOIN points pt ON h.point_id=pt.id "
               "WHERE h.closed_at IS NOT NULL "
               "AND substr(h.closed_at,1,10) BETWEEN ? AND ? "
               "AND (? IS NULL OR pt.team_id=?)", (start, end, team_id, team_id))
    return {
        "total": total,
        "submitted": submitted,
        "approved": approved,
        "pending_review": sum(1 for t in tasks if t["status"] == "submitted"),
        "new_hazards": len(hazards),
        "closed_hazards": len(closed),
        "open_hazards": q1("SELECT COUNT(*) c FROM hazards h JOIN points pt ON h.point_id=pt.id "
                           "WHERE h.status!='closed' AND (? IS NULL OR pt.team_id=?)",
                           (team_id, team_id))["c"],
        "submit_rate": round(submitted / total * 100, 1) if total else None,
        "pass_rate": round(approved / total * 100, 1) if total else None,
    }


def next_hazard_no():
    prefix = today_str().replace("-", "")
    row = q1("SELECT hazard_no FROM hazards WHERE hazard_no LIKE ? "
             "ORDER BY hazard_no DESC LIMIT 1", (prefix + "%",))
    seq = int(row["hazard_no"][-3:]) + 1 if row and row["hazard_no"] else 1
    return prefix + f"{seq:03d}"


def match_rule(text):
    t = (text or "").lower()
    if not t:
        return None
    best = None
    for r in q("SELECT * FROM rules WHERE active=1 ORDER BY id"):
        words = [w.strip() for w in (r["keywords"] or "").split(",")
                 if w.strip() and w.strip().lower() in t]
        if words and (not best or len(words) > len(best["words"])):
            best = {"rule_id": r["id"], "category": r["category"], "level": r["level"],
                    "tip": r["tip"], "words": words, "version": r["version"]}
    return best


def managers_of_team(team_id):
    return [u["id"] for u in q("SELECT id FROM users WHERE role='manager' AND active=1 AND team_id=?",
                               (team_id,))]


def notify(to_ids, kind, title, body, biz_type, biz_id):
    seen = set()
    for uid in to_ids or []:
        if not uid or uid in seen:
            continue
        seen.add(uid)
        run("INSERT INTO notifications(to_user,type,title,body,biz_type,biz_id,created_at,read) "
            "VALUES(?,?,?,?,?,?,?,0)",
            (uid, kind, title, body, biz_type, biz_id, now_str()))


def unread_count(uid):
    row = q1("SELECT COUNT(*) c FROM notifications WHERE to_user=? AND read=0", (uid,))
    return row["c"] if row else 0


def build_report(start, end):
    m = metrics(start, end)
    tasks = q("SELECT t.id, t.status FROM tasks t JOIN plans p ON t.plan_id=p.id "
              "WHERE p.status='published' AND t.status!='cancelled' "
              "AND p.plan_date BETWEEN ? AND ?", (start, end))
    first_pass = 0
    resubmit = 0
    with_records = 0
    for t in tasks:
        recs = q("SELECT status FROM records WHERE task_id=? ORDER BY id", (t["id"],))
        if recs:
            with_records += 1
            if recs[0]["status"] == "approved":
                first_pass += 1
            if len(recs) > 1:
                resubmit += 1
    quality = {
        "reviewed": with_records,
        "first_pass_rate": round(first_pass / with_records * 100, 1) if with_records else None,
        "rejected": q1("SELECT COUNT(*) c FROM records r JOIN tasks t ON r.task_id=t.id "
                       "JOIN plans p ON t.plan_id=p.id WHERE r.status='rejected' "
                       "AND p.plan_date BETWEEN ? AND ?", (start, end))["c"],
        "resubmit_tasks": resubmit,
    }
    teams = q("SELECT tm.id, tm.name, COUNT(t.id) total, "
              "SUM(CASE WHEN t.status IN ('submitted','need_supplement','approved') THEN 1 ELSE 0 END) submitted, "
              "SUM(CASE WHEN t.status='approved' THEN 1 ELSE 0 END) approved "
              "FROM teams tm LEFT JOIN plans p ON p.team_id=tm.id AND p.status='published' "
              "AND p.plan_date BETWEEN ? AND ? "
              "LEFT JOIN tasks t ON t.plan_id=p.id AND t.status!='cancelled' "
              "GROUP BY tm.id ORDER BY tm.code", (start, end))
    for tm in teams:
        tm["hazards"] = q1("SELECT COUNT(*) c FROM hazards h JOIN points pt ON h.point_id=pt.id "
                          "WHERE pt.team_id=?", (tm["id"],))["c"]
    points = q("SELECT pt.name, pt.area, COUNT(h.id) c FROM points pt "
               "LEFT JOIN hazards h ON h.point_id=pt.id GROUP BY pt.id "
               "ORDER BY c DESC, pt.code")
    open_levels = q("SELECT level, COUNT(*) c FROM hazards WHERE status!='closed' GROUP BY level")
    return {"start": start, "end": end, "metrics": m, "quality": quality,
            "teams": teams, "points": points, "open_levels": open_levels}


@app.route("/admin")
@login_required("admin")
def admin_dashboard():
    today = today_str()
    week_start = (datetime.date.today() - datetime.timedelta(days=6)).isoformat()
    today_m = metrics(today, today)
    week_m = metrics(week_start, today)
    level_dist = q("SELECT level, COUNT(*) c FROM hazards "
                   "WHERE status!='closed' GROUP BY level")
    team_stats = q(
        "SELECT tm.name, COUNT(t.id) total, "
        "SUM(CASE WHEN t.status IN ('submitted','need_supplement','approved') "
        "THEN 1 ELSE 0 END) submitted, "
        "SUM(CASE WHEN t.status='approved' THEN 1 ELSE 0 END) approved "
        "FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN teams tm ON p.team_id=tm.id "
        "WHERE p.status='published' AND p.plan_date=? GROUP BY tm.id", (today,))
    recent = q(
        "SELECT t.id, t.status, pt.name AS point_name, u.name AS assignee_name, "
        "p.plan_date FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN points pt ON t.point_id=pt.id LEFT JOIN users u ON t.assignee_id=u.id "
        "WHERE p.status='published' ORDER BY p.plan_date DESC, t.seq LIMIT 12")
    return render_template("admin_dashboard.html", today_m=today_m, week_m=week_m,
                           level_dist=level_dist, team_stats=team_stats,
                           recent=recent, week_start=week_start)


@app.route("/admin/plans")
@login_required("admin", "manager")
def plans_list():
    u = current_user()
    search = request.args.get("q", "").strip()
    start = request.args.get("start", "").strip()
    end = request.args.get("end", "").strip()
    where = []
    params = []
    if u["role"] != "admin":
        where.append("p.team_id=?")
        params.append(u["team_id"])
    if search:
        where.append("p.name LIKE ?")
        params.append("%" + search + "%")
    if start:
        where.append("p.plan_date >= ?")
        params.append(start)
    if end:
        where.append("p.plan_date <= ?")
        params.append(end)
    sql = ("SELECT p.*, tm.name AS team_name, "
           "(SELECT COUNT(*) FROM tasks t WHERE t.plan_id=p.id) task_count "
           "FROM plans p LEFT JOIN teams tm ON p.team_id=tm.id ")
    if where:
        sql += "WHERE " + " AND ".join(where) + " "
    sql += "ORDER BY p.plan_date DESC, p.id DESC"
    plans = q(sql, tuple(params))
    return render_template("plans.html", plans=plans, search=search, start=start, end=end)


@app.route("/admin/plan/new", methods=["GET", "POST"])
@login_required("admin", "manager")
def plan_new():
    u = current_user()
    if u["role"] == "admin":
        teams = q("SELECT * FROM teams WHERE active=1 ORDER BY code")
        points = q("SELECT * FROM points WHERE active=1 ORDER BY team_id, code")
        people = q("SELECT * FROM users WHERE role IN ('inspector','manager') "
                   "AND active=1 ORDER BY team_id, id")
        templates = q("SELECT * FROM plan_templates ORDER BY id DESC")
    else:
        teams = q("SELECT * FROM teams WHERE id=? AND active=1", (u["team_id"],))
        points = q("SELECT * FROM points WHERE active=1 AND team_id=? ORDER BY code",
                   (u["team_id"],))
        people = q("SELECT * FROM users WHERE role IN ('inspector','manager') "
                   "AND active=1 AND team_id=? ORDER BY id", (u["team_id"],))
        templates = q("SELECT * FROM plan_templates WHERE team_id=? ORDER BY id DESC",
                      (u["team_id"],))

    selected = None
    template_id = request.args.get("template_id", type=int)
    if template_id:
        selected = q1("SELECT * FROM plan_templates WHERE id=?", (template_id,))
        if selected and u["role"] == "manager" and selected["team_id"] != u["team_id"]:
            selected = None
    selected_point_ids = []
    if selected:
        selected_point_ids = [int(x) for x in (selected["point_ids"] or "").split(",") if x.strip()]

    if request.method == "POST":
        name = request.form.get("name", "").strip()
        plan_date = request.form.get("plan_date") or today_str()
        ptype = request.form.get("ptype", "daily")
        team_id = request.form.get("team_id", type=int)
        assignee_id = request.form.get("assignee_id", type=int)
        point_ids = request.form.getlist("point_ids", type=int)
        window = request.form.get("window", "08:30-11:30").strip()
        activity = request.form.get("activity", "").strip() or None
        if not name or not team_id or not assignee_id or not point_ids:
            flash("请填写计划名称，并选择队伍、执行人和至少一个点位")
            return redirect(url_for("plan_new"))
        if not parse_window(window):
            flash("时间窗格式应为 HH:MM-HH:MM，例如 08:30-11:30")
            return redirect(url_for("plan_new"))
        assignee = q1("SELECT * FROM users WHERE id=? AND active=1", (assignee_id,))
        if not assignee or (assignee["team_id"] != team_id and assignee["role"] != "admin"):
            flash("执行人不属于所选队伍")
            return redirect(url_for("plan_new"))

        rows = q("SELECT t.window, pt.name AS point_name FROM tasks t "
                 "JOIN plans p ON t.plan_id=p.id JOIN points pt ON t.point_id=pt.id "
                 "WHERE p.plan_date=? AND t.assignee_id=? AND p.status!='cancelled' "
                 "AND t.status!='cancelled'", (plan_date, assignee_id))
        conflicts = [r for r in rows if windows_overlap(r["window"], window)]
        if conflicts:
            names = "、".join("%s（%s）" % (r["point_name"], r["window"]) for r in conflicts)
            flash("执行人在该时间窗已有任务：%s，请调整时间或人员" % names)
            return redirect(url_for("plan_new"))

        plan_id = run(
            "INSERT INTO plans(name,plan_date,ptype,team_id,status,activity,"
            "created_by,created_at) VALUES(?,?,?,?,?,?,?,?)",
            (name, plan_date, ptype, team_id, "draft", activity, u["id"], now_str()))
        seq = 0
        for pid in point_ids:
            seq += 1
            p = q1("SELECT * FROM points WHERE id=?", (pid,))
            checklist = "；".join(
                x["name"] for x in q("SELECT name FROM check_items WHERE ptype=?",
                                     (p["ptype"],))) or "现场检查"
            run("INSERT INTO tasks(plan_id,point_id,assignee_id,seq,window,status,"
                "checklist) VALUES(?,?,?,?,?,?,?)",
                (plan_id, pid, assignee_id, seq, window, "pending", checklist))
        if request.form.get("save_template"):
            run("INSERT INTO plan_templates(name,ptype,team_id,assignee_id,point_ids,window,created_by,created_at) "
                "VALUES(?,?,?,?,?,?,?,?)",
                (name, ptype, team_id, assignee_id, ",".join(str(x) for x in point_ids),
                 window, u["id"], now_str()))
            flash("计划已保存为草稿，并保存为模板")
        else:
            flash("计划已保存为草稿，请在计划列表发布")
        return redirect(url_for("plans_list"))

    return render_template("plan_new.html", teams=teams, points=points,
                           people=people, default_date=today_str(), templates=templates,
                           selected=selected, selected_point_ids=selected_point_ids)


@app.route("/admin/plan/<int:plan_id>/cancel", methods=["GET", "POST"])
@login_required("admin", "manager")
def plan_cancel(plan_id):
    u = current_user()
    plan = q1("SELECT * FROM plans WHERE id=?", (plan_id,))
    if not plan:
        abort(404)
    if u["role"] == "manager" and plan["team_id"] != u["team_id"]:
        abort(403)
    if request.method == "GET":
        return render_template("plan_cancel.html", plan=plan)
    reason = request.form.get("cancel_reason", "").strip()
    if plan["status"] != "published":
        flash("只有已发布计划可以取消")
        return redirect(url_for("plans_list"))
    if not reason:
        flash("请填写取消原因")
        return redirect(url_for("plans_list"))
    db = get_db()
    cur = db.execute("UPDATE plans SET status='cancelled', cancel_reason=? "
                     "WHERE id=? AND status='published'", (reason, plan_id))
    if cur.rowcount == 0:
        db.rollback()
        flash("计划状态已变化，请刷新后查看")
    else:
        db.execute("UPDATE tasks SET status='cancelled' WHERE plan_id=? "
                   "AND status IN ('pending','need_supplement')", (plan_id,))
        db.commit()
        flash("计划已取消")
    return redirect(url_for("plans_list"))


@app.route("/admin/plan/<int:plan_id>")
@login_required("admin", "manager")
def plan_detail(plan_id):
    u = current_user()
    plan = q1("SELECT p.*, tm.name AS team_name FROM plans p "
              "LEFT JOIN teams tm ON p.team_id=tm.id WHERE p.id=?", (plan_id,))
    if not plan:
        abort(404)
    if u["role"] == "manager" and plan["team_id"] != u["team_id"]:
        abort(403)
    tasks = q("SELECT t.*, pt.name AS point_name, pt.code AS point_code, "
              "u.name AS assignee_name, "
              "(SELECT COUNT(*) FROM records r WHERE r.task_id=t.id) record_count, "
              "(SELECT COUNT(*) FROM hazards h JOIN records r ON h.record_id=r.id "
              " WHERE r.task_id=t.id) hazard_count "
              "FROM tasks t JOIN points pt ON t.point_id=pt.id "
              "LEFT JOIN users u ON t.assignee_id=u.id "
              "WHERE t.plan_id=? ORDER BY t.seq", (plan_id,))
    return render_template("plan_detail.html", plan=plan, tasks=tasks)


@app.route("/admin/plan/<int:plan_id>/edit", methods=["GET", "POST"])
@login_required("admin", "manager")
def plan_edit(plan_id):
    u = current_user()
    plan = q1("SELECT * FROM plans WHERE id=?", (plan_id,))
    if not plan:
        abort(404)
    if u["role"] == "manager" and plan["team_id"] != u["team_id"]:
        abort(403)
    if plan["status"] != "draft":
        flash("只有草稿计划可以编辑")
        return redirect(url_for("plan_detail", plan_id=plan_id))
    if u["role"] == "admin":
        teams = q("SELECT * FROM teams WHERE active=1 ORDER BY code")
        points = q("SELECT * FROM points WHERE active=1 ORDER BY team_id, code")
        people = q("SELECT * FROM users WHERE role IN ('inspector','manager') AND active=1 ORDER BY team_id, id")
    else:
        teams = q("SELECT * FROM teams WHERE id=? AND active=1", (u["team_id"],))
        points = q("SELECT * FROM points WHERE active=1 AND team_id=? ORDER BY code", (u["team_id"],))
        people = q("SELECT * FROM users WHERE role IN ('inspector','manager') AND active=1 AND team_id=? ORDER BY id", (u["team_id"],))
    if request.method == "POST":
        name = request.form.get("name", "").strip()
        plan_date = request.form.get("plan_date") or today_str()
        ptype = request.form.get("ptype", "daily")
        team_id = request.form.get("team_id", type=int)
        assignee_id = request.form.get("assignee_id", type=int)
        point_ids = request.form.getlist("point_ids", type=int)
        window = request.form.get("window", "08:30-11:30").strip()
        activity = request.form.get("activity", "").strip() or None
        if not name or not team_id or not assignee_id or not point_ids or not parse_window(window):
            flash("请完整填写计划信息")
            return redirect(url_for("plan_edit", plan_id=plan_id))
        assignee = q1("SELECT * FROM users WHERE id=? AND active=1", (assignee_id,))
        if not assignee or (assignee["team_id"] != team_id and assignee["role"] != "admin"):
            flash("执行人不属于所选队伍")
            return redirect(url_for("plan_edit", plan_id=plan_id))
        rows = q("SELECT t.window, pt.name AS point_name FROM tasks t "
                 "JOIN plans p ON t.plan_id=p.id JOIN points pt ON t.point_id=pt.id "
                 "WHERE p.plan_date=? AND t.assignee_id=? AND p.status!='cancelled' "
                 "AND t.status!='cancelled' AND p.id!=?", (plan_date, assignee_id, plan_id))
        conflicts = [r for r in rows if windows_overlap(r["window"], window)]
        if conflicts:
            flash("执行人在该时间窗已有任务，请调整")
            return redirect(url_for("plan_edit", plan_id=plan_id))
        db = get_db()
        try:
            db.execute("UPDATE plans SET name=?, plan_date=?, ptype=?, team_id=?, activity=? WHERE id=?",
                       (name, plan_date, ptype, team_id, activity, plan_id))
            db.execute("DELETE FROM tasks WHERE plan_id=?", (plan_id,))
            for idx, pid in enumerate(point_ids, 1):
                pt = q1("SELECT * FROM points WHERE id=?", (pid,))
                checklist = "；".join(x["name"] for x in q("SELECT name FROM check_items WHERE ptype=?", (pt["ptype"],))) or "现场检查"
                db.execute("INSERT INTO tasks(plan_id,point_id,assignee_id,seq,window,status,checklist) "
                           "VALUES(?,?,?,?,?,?,?)", (plan_id, pid, assignee_id, idx, window, "pending", checklist))
            db.commit()
        except sqlite3.DatabaseError:
            db.rollback()
            flash("保存失败，请重试")
            return redirect(url_for("plan_edit", plan_id=plan_id))
        flash("计划已更新")
        return redirect(url_for("plans_list"))
    existing_ids = [r["point_id"] for r in q("SELECT point_id FROM tasks WHERE plan_id=?", (plan_id,))]
    return render_template("plan_edit.html", plan=plan, teams=teams, points=points,
                           people=people, point_ids=existing_ids)


@app.route("/admin/plan/<int:plan_id>/delete", methods=["POST"])
@login_required("admin", "manager")
def plan_delete(plan_id):
    u = current_user()
    plan = q1("SELECT * FROM plans WHERE id=?", (plan_id,))
    if not plan:
        abort(404)
    if u["role"] == "manager" and plan["team_id"] != u["team_id"]:
        abort(403)
    if plan["status"] != "draft":
        flash("只有草稿计划可以删除")
        return redirect(url_for("plan_detail", plan_id=plan_id))
    db = get_db()
    db.execute("DELETE FROM tasks WHERE plan_id=?", (plan_id,))
    db.execute("DELETE FROM plans WHERE id=?", (plan_id,))
    db.commit()
    flash("草稿计划已删除")
    return redirect(url_for("plans_list"))


@app.route("/admin/plan/<int:plan_id>/publish", methods=["POST"])
@login_required("admin", "manager")
def plan_publish(plan_id):
    u = current_user()
    plan = q1("SELECT * FROM plans WHERE id=?", (plan_id,))
    if not plan:
        abort(404)
    if u["role"] == "manager" and plan["team_id"] != u["team_id"]:
        abort(403)
    cur = get_db().execute("UPDATE plans SET status='published' WHERE id=? AND status='draft'", (plan_id,))
    get_db().commit()
    if cur.rowcount == 0:
        flash("计划已发布或状态已变化，未重复下发")
    else:
        for t in q("SELECT t.id, t.assignee_id, t.window, pt.name AS point_name "
                   "FROM tasks t JOIN points pt ON t.point_id=pt.id WHERE t.plan_id=?", (plan_id,)):
            notify([t["assignee_id"]], "plan", "新巡检任务：%s" % plan["name"],
                   "%s（%s），请在移动端按时完成" % (t["point_name"], t["window"]),
                   "task", t["id"])
        flash("计划已发布，任务已下发")
    return redirect(url_for("plans_list"))


# ---------------------------------------------------------------------------
# 巡检负责人端
# ---------------------------------------------------------------------------
@app.route("/manager")
@login_required("manager")
def manager_home():
    u = current_user()
    review_tasks = q(
        "SELECT t.id, t.status, t.window, pt.name AS point_name, "
        "u.name AS assignee_name, p.plan_date, r.id AS record_id "
        "FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN points pt ON t.point_id=pt.id LEFT JOIN users u ON t.assignee_id=u.id "
        "LEFT JOIN records r ON r.id=(SELECT MAX(id) FROM records WHERE task_id=t.id) "
        "WHERE p.team_id=? AND t.status='submitted' ORDER BY p.plan_date DESC, t.seq",
        (u["team_id"],))
    need_fix = q(
        "SELECT t.id, t.status, pt.name AS point_name, u.name AS assignee_name, "
        "p.plan_date FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN points pt ON t.point_id=pt.id LEFT JOIN users u ON t.assignee_id=u.id "
        "WHERE p.team_id=? AND t.status='need_supplement' "
        "ORDER BY p.plan_date DESC, t.seq", (u["team_id"],))
    hazards = q(
        "SELECT h.*, pt.name AS point_name, pt.team_id, u.name AS assignee_name "
        "FROM hazards h JOIN points pt ON h.point_id=pt.id "
        "LEFT JOIN users u ON h.assignee_id=u.id "
        "WHERE pt.team_id=? ORDER BY "
        "CASE h.status WHEN 'pending_assign' THEN 0 WHEN 'pending_verify' THEN 1 "
        "WHEN 'processing' THEN 2 ELSE 3 END, h.id DESC", (u["team_id"],))
    overdue_tasks = q(
        "SELECT t.id, t.window, t.status, pt.name AS point_name, "
        "u.name AS assignee_name, p.name AS plan_name, p.plan_date "
        "FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN points pt ON t.point_id=pt.id LEFT JOIN users u ON t.assignee_id=u.id "
        "WHERE p.team_id=? AND p.status='published' AND t.status='overdue' "
        "ORDER BY p.plan_date DESC, t.seq", (u["team_id"],))
    open_hazards = [h for h in hazards if h["status"] != "closed"]
    overdue_count = sum(1 for h in open_hazards if is_overdue(h))
    return render_template("manager_home.html", overdue_tasks=overdue_tasks, review_tasks=review_tasks,
                           need_fix=need_fix, hazards=open_hazards,
                           overdue_count=overdue_count)


@app.route("/review/<int:task_id>", methods=["GET", "POST"])
@login_required("admin", "manager")
def review_task(task_id):
    u = current_user()
    task = get_task(task_id)
    if not task:
        abort(404)
    if not can_manage_task(u, task):
        abort(403)
    records = q("SELECT r.*, u.name AS submitter_name FROM records r "
                "LEFT JOIN users u ON r.submitter_id=u.id "
                "WHERE r.task_id=? ORDER BY r.id DESC", (task_id,))
    record = records[0] if records else None

    if request.method == "POST":
        if task["status"] != "submitted" or not record or record["status"] != "submitted":
            flash("该任务当前不在待审核状态")
            return redirect(url_for("review_task", task_id=task_id))
        action = request.form.get("action")
        comment = request.form.get("comment", "").strip()
        if action == "reject" and not comment:
            flash("退回需填写具体补充要求")
            return redirect(url_for("review_task", task_id=task_id))
        db = get_db()
        try:
            if action == "approve":
                cur = db.execute("UPDATE records SET status='approved', reviewer_id=?, reviewed_at=? "
                                 "WHERE id=? AND status='submitted'",
                                 (u["id"], now_str(), record["id"]))
                task_cur = db.execute("UPDATE tasks SET status='approved' "
                                      "WHERE id=? AND status='submitted'", (task_id,))
            elif action == "reject":
                cur = db.execute("UPDATE records SET status='rejected', reviewer_id=?, "
                                 "review_comment=?, reviewed_at=? WHERE id=? AND status='submitted'",
                                 (u["id"], comment, now_str(), record["id"]))
                task_cur = db.execute("UPDATE tasks SET status='need_supplement' "
                                      "WHERE id=? AND status='submitted'", (task_id,))
            else:
                db.rollback()
                flash("未知操作")
                return redirect(url_for("review_task", task_id=task_id))
            if cur.rowcount == 0 or task_cur.rowcount == 0:
                db.rollback()
                flash("该记录已被其他负责人处理，请刷新后查看")
                return redirect(url_for("review_task", task_id=task_id))
            db.commit()
        except sqlite3.OperationalError:
            db.rollback()
            flash("当前操作繁忙，请稍后重试")
            return redirect(url_for("review_task", task_id=task_id))
        notify([record["submitter_id"]], "review_result",
               "记录已通过" if action == "approve" else "记录被退回",
               "%s %s" % (task["point_name"], "审核通过" if action == "approve" else "需补充：" + comment),
               "task", task_id)
        flash("审核通过，任务已计入完成" if action == "approve" else "已退回，巡检员可补充后重新提交")
        return redirect(url_for("manager_home"))

    hazard = q1("SELECT * FROM hazards WHERE record_id=?", (record["id"],)) if record else None
    rule_result = None
    if record and record.get("rule_result"):
        try:
            rule_result = json.loads(record["rule_result"])
        except (ValueError, TypeError):
            rule_result = None
    return render_template("review.html", task=task, records=records,
                           record=record, hazard=hazard, rule_result=rule_result)


# ---------------------------------------------------------------------------
# 巡检员移动端
# ---------------------------------------------------------------------------
@app.route("/inspector")
@login_required("inspector")
def inspector_home():
    u = current_user()
    tasks = q(
        "SELECT t.*, p.name AS plan_name, p.plan_date, p.ptype, pt.name AS point_name, "
        "pt.area, pt.location FROM tasks t JOIN plans p ON t.plan_id=p.id "
        "JOIN points pt ON t.point_id=pt.id "
        "WHERE t.assignee_id=? AND p.status='published' "
        "ORDER BY p.plan_date DESC, t.seq", (u["id"],))
    hazards = q(
        "SELECT h.*, pt.name AS point_name FROM hazards h "
        "JOIN points pt ON h.point_id=pt.id WHERE h.assignee_id=? "
        "AND h.status IN ('processing','pending_verify') ORDER BY h.id DESC", (u["id"],))
    approved = sum(1 for t in tasks if t["status"] == "approved")
    return render_template("inspector_home.html", tasks=tasks, hazards=hazards,
                           approved=approved, unapproved=len(tasks) - approved)


@app.route("/inspector/hazard/new", methods=["GET", "POST"])
@login_required("inspector")
def hazard_report():
    u = current_user()
    points = q("SELECT * FROM points WHERE active=1 AND team_id=? ORDER BY code",
               (u["team_id"],))
    if request.method == "POST":
        point_id = request.form.get("point_id", type=int)
        description = request.form.get("description", "").strip()
        level = request.form.get("level", "normal")
        point = q1("SELECT * FROM points WHERE id=? AND active=1", (point_id,))
        if not point or point["team_id"] != u["team_id"]:
            flash("请选择本队有效的巡检点位")
            return redirect(url_for("hazard_report"))
        if not description:
            flash("请填写问题描述")
            return redirect(url_for("hazard_report"))
        if level not in ("normal", "major", "urgent"):
            level = "normal"
        photo = save_photo(request.files.get("photo"))
        if not photo:
            flash("请上传现场照片")
            return redirect(url_for("hazard_report"))
        due = (datetime.datetime.now() + datetime.timedelta(
            hours=LEVEL_HOURS.get(level, 24))).strftime("%Y-%m-%d %H:%M")
        prev = q("SELECT id FROM hazards WHERE point_id=? ORDER BY id DESC LIMIT 3", (point_id,))
        related = ",".join(str(r["id"]) for r in prev)
        hno = next_hazard_no()
        hazard_id = run("INSERT INTO hazards(hazard_no,record_id,reporter_id,point_id,description,level,status,"
                        "due_at,created_at,report_photo,transfers,related_ids) "
                        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?)",
                        (hno, None, u["id"], point_id, description, level, "pending_assign",
                         due, now_str(), photo, "[]", related))
        notify(managers_of_team(point["team_id"]), "hazard",
               "独立隐患上报：%s" % hno,
               "%s：%s" % (point["name"], description), "hazard", hazard_id)
        flash("隐患已上报，等待负责人指派")
        return redirect(url_for("inspector_home"))
    return render_template("hazard_report.html", points=points)


@app.route("/task/<int:task_id>", methods=["GET", "POST"])
@login_required("inspector")
def task_form(task_id):
    u = current_user()
    task = get_task(task_id)
    if not task:
        abort(404)
    if task["assignee_id"] != u["id"]:
        abort(403)
    records = q("SELECT r.*, u.name AS submitter_name FROM records r "
                "LEFT JOIN users u ON r.submitter_id=u.id "
                "WHERE r.task_id=? ORDER BY r.id DESC", (task_id,))
    last = records[0] if records else None

    if request.method == "POST":
        if task["status"] not in ("pending", "need_supplement"):
            flash("该任务当前不可提交")
            return redirect(url_for("task_form", task_id=task_id))
        result = request.form.get("result", "normal")
        description = request.form.get("description", "").strip()
        level = request.form.get("level", "normal") if result == "abnormal" else None
        location_info = request.form.get("location_info", "").strip()[:500] or None
        rule = match_rule(description) if result == "abnormal" else None
        rule_result = json.dumps(rule, ensure_ascii=False) if rule else None
        photo = save_photo(request.files.get("photo"))
        if result == "abnormal" and not description:
            flash("异常结果需填写问题描述")
            return redirect(url_for("task_form", task_id=task_id))
        if not photo and last and last["photo"]:
            photo = last["photo"]
        if not photo:
            flash("请上传现场照片")
            return redirect(url_for("task_form", task_id=task_id))
        db = get_db()
        try:
            cur = db.execute(
                "INSERT INTO records(task_id,point_id,submitter_id,result,description,"
                "level,photo,location_info,rule_result,status,created_at) "
                "VALUES(?,?,?,?,?,?,?,?,?,?,?)",
                (task_id, task["point_id"], u["id"], result, description, level,
                 photo, location_info, rule_result, "submitted", now_str()))
            record_id = cur.lastrowid
            task_cur = db.execute("UPDATE tasks SET status='submitted' "
                                  "WHERE id=? AND status IN ('pending','need_supplement')",
                                  (task_id,))
            if task_cur.rowcount == 0:
                db.rollback()
                flash("任务状态已变化，请刷新后重试")
                return redirect(url_for("task_form", task_id=task_id))
            if result == "abnormal":
                due = (datetime.datetime.now() + datetime.timedelta(
                    hours=LEVEL_HOURS.get(level, 24))).strftime("%Y-%m-%d %H:%M")
                prev = db.execute("SELECT id FROM hazards WHERE point_id=? ORDER BY id DESC LIMIT 3",
                                  (task["point_id"],)).fetchall()
                related = ",".join(str(r[0]) for r in prev)
                db.execute("INSERT INTO hazards(hazard_no,record_id,point_id,description,level,status,"
                           "due_at,created_at,transfers,related_ids) VALUES(?,?,?,?,?,?,?,?,?,?)",
                           (next_hazard_no(), record_id, task["point_id"], description, level,
                            "pending_assign", due, now_str(), "[]", related))
            db.commit()
        except sqlite3.IntegrityError:
            db.rollback()
            flash("你已提交过该任务，请等待审核")
            return redirect(url_for("inspector_home"))
        except sqlite3.OperationalError:
            db.rollback()
            flash("当前提交繁忙，请稍后重试")
            return redirect(url_for("task_form", task_id=task_id))
        notify(managers_of_team(task["team_id"]), "review",
               "记录待审核：%s" % task["point_name"],
               "%s 已提交现场记录，请及时审核" % u["name"], "task", task_id)
        flash("记录已提交，异常已生成隐患待负责人指派" if result == "abnormal"
              else "记录已提交，等待巡检负责人审核")
        return redirect(url_for("inspector_home"))

    rules = q("SELECT * FROM rules WHERE active=1 ORDER BY id")
    return render_template("task_form.html", task=task, records=records, last=last, rules=rules)


@app.route("/hazard/<int:hazard_id>", methods=["GET", "POST"])
@login_required("admin", "manager", "inspector")
def hazard_detail(hazard_id):
    u = current_user()
    h = get_hazard(hazard_id)
    if not h:
        abort(404)
    if u["role"] == "manager" and h["team_id"] != u["team_id"]:
        abort(403)
    if u["role"] == "inspector" and h["assignee_id"] != u["id"] and h["reporter_id"] != u["id"]:
        # 巡检员也可查看自己上报的隐患（只读）
        if h["submitter_id"] != u["id"]:
            abort(403)

    if request.method == "POST":
        action = request.form.get("action")
        if action == "assign" and u["role"] in ("admin", "manager"):
            if h["status"] != "pending_assign":
                flash("该隐患当前不可指派")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            assignee_id = request.form.get("assignee_id", type=int)
            note = request.form.get("assign_note", "").strip()
            if not assignee_id:
                flash("请选择处理人")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            due = (datetime.datetime.now() + datetime.timedelta(
                hours=LEVEL_HOURS.get(h["level"], 24))).strftime("%Y-%m-%d %H:%M")
            cur = get_db().execute("UPDATE hazards SET status='processing', assignee_id=?, "
                                   "assign_note=?, due_at=? WHERE id=? AND status='pending_assign'",
                                   (assignee_id, note, due, hazard_id))
            get_db().commit()
            if cur.rowcount == 0:
                flash("该隐患已被其他负责人处理，请刷新后查看")
            else:
                notify([assignee_id], "hazard", "隐患指派：%s" % h["hazard_no"],
                       "%s：%s（时限 %s）" % (h["point_name"], h["description"], due),
                       "hazard", hazard_id)
                flash("已指派，处理人可在移动端反馈")
        elif action == "transfer" and u["role"] in ("admin", "manager"):
            if h["status"] != "processing":
                flash("该隐患当前不可转派")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            to_id = request.form.get("assignee_id", type=int)
            reason = request.form.get("transfer_reason", "").strip()
            target = q1("SELECT * FROM users WHERE id=? AND active=1", (to_id,))
            if not target or target["team_id"] != h["team_id"] or to_id == h["assignee_id"]:
                flash("请选择本队其他处理人")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            if not reason:
                flash("请填写转派原因")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            try:
                transfers = json.loads(h["transfers"] or "[]")
            except (ValueError, TypeError):
                transfers = []
            transfers.append({"from_id": h["assignee_id"], "from_name": h["assignee_name"] or "",
                              "to_id": to_id, "to_name": target["name"],
                              "reason": reason, "time": now_str()})
            cur = get_db().execute("UPDATE hazards SET assignee_id=?, transfers=? "
                                   "WHERE id=? AND status='processing'",
                                   (to_id, json.dumps(transfers, ensure_ascii=False), hazard_id))
            get_db().commit()
            if cur.rowcount == 0:
                flash("该隐患状态已变化，请刷新后查看")
            else:
                notify([to_id], "hazard", "隐患转派：%s" % h["hazard_no"],
                       "%s：%s" % (h["point_name"], reason), "hazard", hazard_id)
                flash("已转派给 %s" % target["name"])
        elif action == "feedback":
            if h["assignee_id"] != u["id"] or h["status"] != "processing":
                flash("当前不可提交处理反馈")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            feedback = request.form.get("feedback", "").strip()
            photo = save_photo(request.files.get("photo"))
            if not feedback or not photo:
                flash("请填写处理措施并上传现场照片")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            cur = get_db().execute("UPDATE hazards SET status='pending_verify', feedback=?, "
                                   "feedback_photo=?, feedback_at=? "
                                   "WHERE id=? AND status='processing' AND assignee_id=?",
                                   (feedback, photo, now_str(), hazard_id, u["id"]))
            get_db().commit()
            if cur.rowcount == 0:
                flash("该隐患状态已变化，请刷新后查看")
            else:
                notify(managers_of_team(h["team_id"]), "hazard", "隐患待核实：%s" % h["hazard_no"],
                       "%s 已提交处理反馈，请核实" % h["point_name"], "hazard", hazard_id)
                flash("处理反馈已提交，等待负责人核实")
        elif action == "verify" and u["role"] in ("admin", "manager"):
            if h["status"] != "pending_verify":
                flash("该隐患当前不可核实")
                return redirect(url_for("hazard_detail", hazard_id=hazard_id))
            close = request.form.get("close") == "1"
            verify = request.form.get("verify_result", "").strip()
            if close:
                cur = get_db().execute("UPDATE hazards SET status='closed', verify_result=?, "
                                       "close_result='核实通过', closed_at=? "
                                       "WHERE id=? AND status='pending_verify'",
                                       (verify, now_str(), hazard_id))
            else:
                cur = get_db().execute("UPDATE hazards SET status='processing', verify_result=? "
                                       "WHERE id=? AND status='pending_verify'",
                                       (verify or "整改未通过，退回处理", hazard_id))
            get_db().commit()
            if cur.rowcount == 0:
                flash("该隐患已被其他负责人处理，请刷新后查看")
            else:
                notify([h["assignee_id"]], "hazard",
                       "隐患已关闭" if close else "隐患退回继续整改",
                       "%s %s" % (h["hazard_no"], h["point_name"]), "hazard", hazard_id)
                flash("核实通过，隐患已关闭" if close else "已退回处理人继续整改")
        if u["role"] == "admin":
            return redirect(url_for("admin_dashboard"))
        if u["role"] == "manager":
            return redirect(url_for("manager_home"))
        return redirect(url_for("inspector_home"))

    # 同队伍处理人
    candidates = q("SELECT * FROM users WHERE active=1 AND team_id=? "
                   "AND role IN ('inspector','manager') ORDER BY role, id",
                   (h["team_id"],))
    transfer_candidates = [c for c in candidates if c["id"] != h["assignee_id"]]
    related_ids = [int(x) for x in (h["related_ids"] or "").split(",") if x.strip().isdigit()]
    related = []
    if related_ids:
        marks = ",".join("?" for _ in related_ids)
        related = q("SELECT id, hazard_no, description, status, level, created_at FROM hazards "
                    "WHERE id IN (%s) ORDER BY id DESC" % marks, tuple(related_ids))
    try:
        transfers = json.loads(h["transfers"] or "[]")
    except (ValueError, TypeError):
        transfers = []
    if u["role"] == "admin":
        back_url = url_for("admin_dashboard")
    elif u["role"] == "manager":
        back_url = url_for("manager_home")
    else:
        back_url = url_for("inspector_home")
    return render_template("hazard_detail.html", h=h, candidates=candidates,
                           transfer_candidates=transfer_candidates,
                           related=related, transfers=transfers,
                           overdue=is_overdue(h), back_url=back_url)


# ---------------------------------------------------------------------------
# 统计
# ---------------------------------------------------------------------------
@app.route("/admin/users")
@login_required("admin")
def admin_users():
    users = q("SELECT u.*, t.name AS team_name FROM users u "
              "LEFT JOIN teams t ON u.team_id=t.id "
              "ORDER BY CASE u.role WHEN 'admin' THEN 0 WHEN 'manager' THEN 1 ELSE 2 END, u.id")
    teams = q("SELECT * FROM teams ORDER BY code")
    return render_template("users.html", users=users, teams=teams, default_password=DEFAULT_PASSWORD)


@app.route("/admin/users/create", methods=["POST"])
@login_required("admin")
def admin_user_create():
    username = request.form.get("username", "").strip()
    name = request.form.get("name", "").strip()
    role = request.form.get("role", "inspector")
    team_id = request.form.get("team_id", type=int)
    post = request.form.get("post", "").strip()
    if not re.fullmatch(r"[A-Za-z0-9_.-]{3,32}", username):
        flash("用户名需为 3-32 位英文、数字、下划线、点或短横线")
        return redirect(url_for("admin_users"))
    if not name:
        flash("请填写姓名")
        return redirect(url_for("admin_users"))
    if q1("SELECT id FROM users WHERE username=?", (username,)):
        flash("用户名已存在")
        return redirect(url_for("admin_users"))
    if role not in ("admin", "manager", "inspector"):
        flash("角色不合法")
        return redirect(url_for("admin_users"))
    if role != "admin" and not team_id:
        flash("非管理员必须选择所属队伍")
        return redirect(url_for("admin_users"))
    run("INSERT INTO users(username,name,role,team_id,post,password_hash,must_change_password) "
        "VALUES(?,?,?,?,?,?,0)",
        (username, name, role, team_id if role != "admin" else None, post,
         hash_password(DEFAULT_PASSWORD)))
    flash("用户已创建，初始密码为 %s" % DEFAULT_PASSWORD)
    return redirect(url_for("admin_users"))


@app.route("/admin/users/<int:user_id>/reset", methods=["POST"])
@login_required("admin")
def admin_user_reset(user_id):
    user = q1("SELECT * FROM users WHERE id=?", (user_id,))
    if not user:
        abort(404)
    password = request.form.get("password", "").strip() or DEFAULT_PASSWORD
    if len(password) < 8:
        flash("新密码至少 8 位")
        return redirect(url_for("admin_users"))
    run("UPDATE users SET password_hash=?, must_change_password=0 WHERE id=?",
        (hash_password(password), user_id))
    delete_user_sessions(user_id)
    flash("已重置 %s 的密码，该用户需要重新登录" % user["username"])
    return redirect(url_for("admin_users"))


@app.route("/admin/users/<int:user_id>/toggle", methods=["POST"])
@login_required("admin")
def admin_user_toggle(user_id):
    user = q1("SELECT * FROM users WHERE id=?", (user_id,))
    if not user:
        abort(404)
    if user_id == current_user()["id"]:
        flash("不能停用当前登录账号")
        return redirect(url_for("admin_users"))
    new_active = 0 if user["active"] else 1
    run("UPDATE users SET active=? WHERE id=?", (new_active, user_id))
    if not new_active:
        delete_user_sessions(user_id)
    flash("已%s用户 %s" % ("停用" if user["active"] else "启用", user["username"]))
    return redirect(url_for("admin_users"))


@app.route("/admin/base")
@login_required("admin")
def admin_base():
    counts = {
        "teams": q1("SELECT COUNT(*) c FROM teams")["c"],
        "points": q1("SELECT COUNT(*) c FROM points")["c"],
        "check_items": q1("SELECT COUNT(*) c FROM check_items")["c"],
    }
    return render_template("base_data.html", counts=counts)


@app.route("/admin/teams", methods=["GET", "POST"])
@login_required("admin")
def admin_teams():
    if request.method == "POST":
        edit_id = request.form.get("id", type=int)
        code = request.form.get("code", "").strip()
        name = request.form.get("name", "").strip()
        duty = request.form.get("duty", "").strip()
        active = 1 if request.form.get("active") else 0
        if not code or not name:
            flash("请填写队伍编码和名称")
        elif q1("SELECT id FROM teams WHERE code=? AND id!=?", (code, edit_id or 0)):
            flash("队伍编码已存在")
        elif edit_id:
            run("UPDATE teams SET code=?, name=?, duty=?, active=? WHERE id=?",
                (code, name, duty, active, edit_id))
            flash("队伍已更新")
        else:
            run("INSERT INTO teams(code,name,duty,active) VALUES(?,?,?,?)",
                (code, name, duty, active))
            flash("队伍已创建")
        return redirect(url_for("admin_teams"))
    teams = q("SELECT * FROM teams ORDER BY code")
    editing = q1("SELECT * FROM teams WHERE id=?", (request.args.get("edit", type=int),)) if request.args.get("edit") else None
    return render_template("teams.html", teams=teams, editing=editing)


@app.route("/admin/teams/<int:team_id>/toggle", methods=["POST"])
@login_required("admin")
def admin_team_toggle(team_id):
    t = q1("SELECT * FROM teams WHERE id=?", (team_id,))
    if not t:
        abort(404)
    run("UPDATE teams SET active=? WHERE id=?", (0 if t["active"] else 1, team_id))
    flash("队伍已%s" % ("停用" if t["active"] else "启用"))
    return redirect(url_for("admin_teams"))


@app.route("/admin/points", methods=["GET", "POST"])
@login_required("admin")
def admin_points():
    if request.method == "POST":
        edit_id = request.form.get("id", type=int)
        code = request.form.get("code", "").strip()
        name = request.form.get("name", "").strip()
        area = request.form.get("area", "").strip()
        ptype = request.form.get("ptype", "").strip()
        team_id = request.form.get("team_id", type=int)
        location = request.form.get("location", "").strip()
        active = 1 if request.form.get("active") else 0
        if not code or not name or not area or not ptype or not team_id:
            flash("请填写编码、名称、区域、类型和责任队伍")
        elif q1("SELECT id FROM points WHERE code=? AND id!=?", (code, edit_id or 0)):
            flash("点位编码已存在")
        elif edit_id:
            run("UPDATE points SET code=?, name=?, area=?, ptype=?, team_id=?, location=?, active=? WHERE id=?",
                (code, name, area, ptype, team_id, location, active, edit_id))
            flash("点位已更新")
        else:
            run("INSERT INTO points(code,name,area,ptype,location,team_id,active) VALUES(?,?,?,?,?,?,?)",
                (code, name, area, ptype, location, team_id, active))
            flash("点位已创建")
        return redirect(url_for("admin_points"))
    points = q("SELECT p.*, t.name team_name FROM points p LEFT JOIN teams t ON p.team_id=t.id ORDER BY p.code")
    teams = q("SELECT * FROM teams ORDER BY code")
    editing = q1("SELECT * FROM points WHERE id=?", (request.args.get("edit", type=int),)) if request.args.get("edit") else None
    ptypes = [r["ptype"] for r in q("SELECT ptype FROM check_items UNION SELECT ptype FROM points ORDER BY ptype") if r["ptype"]]
    if editing and editing["ptype"] not in ptypes:
        ptypes.append(editing["ptype"])
    return render_template("points.html", points=points, teams=teams, editing=editing, ptypes=ptypes)


@app.route("/admin/points/<int:point_id>/toggle", methods=["POST"])
@login_required("admin")
def admin_point_toggle(point_id):
    p = q1("SELECT * FROM points WHERE id=?", (point_id,))
    if not p:
        abort(404)
    run("UPDATE points SET active=? WHERE id=?", (0 if p["active"] else 1, point_id))
    flash("点位已%s" % ("停用" if p["active"] else "启用"))
    return redirect(url_for("admin_points"))


@app.route("/admin/items", methods=["GET", "POST"])
@login_required("admin")
def admin_items():
    if request.method == "POST":
        edit_id = request.form.get("id", type=int)
        ptype = request.form.get("ptype", "").strip()
        name = request.form.get("name", "").strip()
        normal = request.form.get("normal_std", "").strip()
        abnormal = request.form.get("abnormal_hint", "").strip()
        if not ptype or not name:
            flash("请填写场所类型和检查事项")
        elif edit_id:
            run("UPDATE check_items SET ptype=?, name=?, normal_std=?, abnormal_hint=? WHERE id=?",
                (ptype, name, normal, abnormal, edit_id))
            flash("检查事项已更新")
        else:
            run("INSERT INTO check_items(ptype,name,normal_std,abnormal_hint) VALUES(?,?,?,?)",
                (ptype, name, normal, abnormal))
            flash("检查事项已创建")
        return redirect(url_for("admin_items"))
    items = q("SELECT * FROM check_items ORDER BY ptype, id")
    editing = q1("SELECT * FROM check_items WHERE id=?", (request.args.get("edit", type=int),)) if request.args.get("edit") else None
    return render_template("items.html", items=items, editing=editing)


@app.route("/admin/rules", methods=["GET", "POST"])
@login_required("admin")
def admin_rules():
    if request.method == "POST":
        edit_id = request.form.get("id", type=int)
        category = request.form.get("category", "").strip()
        keywords = request.form.get("keywords", "").strip()
        level = request.form.get("level", "normal")
        tip = request.form.get("tip", "").strip()
        if not category or not keywords:
            flash("请填写类别和关键词")
        else:
            kws = ",".join(w.strip() for w in keywords.replace("，", ",").split(",") if w.strip())
            if edit_id:
                old = q1("SELECT * FROM rules WHERE id=?", (edit_id,))
                ver = "v1"
                if old:
                    num = "".join(ch for ch in (old["version"] or "v1") if ch.isdigit()) or "1"
                    ver = "v%d" % (int(num) + 1)
                run("UPDATE rules SET category=?, keywords=?, level=?, tip=?, version=? WHERE id=?",
                    (category, kws, level, tip, ver, edit_id))
                flash("规则已更新，版本 %s" % ver)
            else:
                run("INSERT INTO rules(category,keywords,level,tip,version,active) VALUES(?,?,?,?,?,1)",
                    (category, kws, level, tip, "v1"))
                flash("规则已创建")
        return redirect(url_for("admin_rules"))
    rules = q("SELECT * FROM rules ORDER BY id")
    editing = q1("SELECT * FROM rules WHERE id=?", (request.args.get("edit", type=int),)) if request.args.get("edit") else None
    test_text = request.args.get("test_text", "")
    test_result = match_rule(test_text) if test_text else None
    return render_template("rules.html", rules=rules, editing=editing,
                           test_text=test_text, test_result=test_result)


@app.route("/admin/rules/<int:rule_id>/toggle", methods=["POST"])
@login_required("admin")
def admin_rule_toggle(rule_id):
    r = q1("SELECT * FROM rules WHERE id=?", (rule_id,))
    if not r:
        abort(404)
    run("UPDATE rules SET active=? WHERE id=?", (0 if r["active"] else 1, rule_id))
    flash("规则已%s" % ("停用" if r["active"] else "启用"))
    return redirect(url_for("admin_rules"))


@app.route("/notices")
@login_required("admin", "manager", "inspector")
def notices():
    u = current_user()
    items = q("SELECT * FROM notifications WHERE to_user=? ORDER BY id DESC", (u["id"],))
    return render_template("notices.html", notices=items)


@app.route("/notices/<int:notice_id>/open")
@login_required("admin", "manager", "inspector")
def notice_open(notice_id):
    u = current_user()
    n = q1("SELECT * FROM notifications WHERE id=? AND to_user=?", (notice_id, u["id"]))
    if not n:
        abort(404)
    run("UPDATE notifications SET read=1 WHERE id=?", (notice_id,))
    if n["biz_type"] == "task":
        if u["role"] == "inspector":
            return redirect(url_for("task_form", task_id=n["biz_id"]))
        return redirect(url_for("review_task", task_id=n["biz_id"]))
    if n["biz_type"] == "hazard":
        return redirect(url_for("hazard_detail", hazard_id=n["biz_id"]))
    return redirect(url_for("plans_list"))


@app.route("/notices/read-all", methods=["POST"])
@login_required("admin", "manager", "inspector")
def notices_read_all():
    u = current_user()
    run("UPDATE notifications SET read=1 WHERE to_user=?", (u["id"],))
    flash("已全部标为已读")
    return redirect(url_for("notices"))


@app.route("/reports")
@login_required("admin")
def reports():
    items = q("SELECT r.*, u.name AS user_name FROM reports r LEFT JOIN users u ON r.generated_by=u.id "
              "ORDER BY r.id DESC")
    selected = None
    selected_data = None
    rid = request.args.get("id", type=int)
    if rid:
        selected = q1("SELECT r.*, u.name AS user_name FROM reports r LEFT JOIN users u ON r.generated_by=u.id "
                      "WHERE r.id=?", (rid,))
        if selected:
            selected_data = json.loads(selected["snapshot"])
    return render_template("reports.html", reports=items, selected=selected,
                           data=selected_data, default_start=(datetime.date.today() - datetime.timedelta(days=6)).isoformat(),
                           default_end=today_str())


@app.route("/reports/generate", methods=["POST"])
@login_required("admin")
def reports_generate():
    start = request.form.get("start_date") or (datetime.date.today() - datetime.timedelta(days=6)).isoformat()
    end = request.form.get("end_date") or today_str()
    if start > end:
        flash("开始日期不能晚于结束日期")
        return redirect(url_for("reports"))
    data = build_report(start, end)
    rid = run("INSERT INTO reports(start_date,end_date,generated_at,generated_by,note,snapshot) "
              "VALUES(?,?,?,?,?,?)",
              (start, end, now_str(), current_user()["id"], "",
               json.dumps(data, ensure_ascii=False)))
    flash("周报已生成")
    return redirect(url_for("reports", id=rid))


@app.route("/reports/<int:report_id>/note", methods=["POST"])
@login_required("admin")
def reports_note(report_id):
    r = q1("SELECT * FROM reports WHERE id=?", (report_id,))
    if not r:
        abort(404)
    run("UPDATE reports SET note=? WHERE id=?", (request.form.get("note", "").strip(), report_id))
    flash("补充说明已保存")
    return redirect(url_for("reports", id=report_id))


@app.route("/reports/<int:report_id>/export")
@login_required("admin")
def reports_export(report_id):
    r = q1("SELECT r.*, u.name AS user_name FROM reports r LEFT JOIN users u ON r.generated_by=u.id "
           "WHERE r.id=?", (report_id,))
    if not r:
        abort(404)
    data = json.loads(r["snapshot"])
    html = render_template("report_export.html", r=r, data=data)
    from flask import Response
    return Response(html, mimetype="text/html",
                    headers={"Content-Disposition": "attachment; filename=report-%d.html" % report_id})


@app.route("/stats")
@login_required("admin", "manager")
def stats():
    u = current_user()
    today = today_str()
    week_start = (datetime.date.today() - datetime.timedelta(days=6)).isoformat()
    if u["role"] == "admin":
        points = q("SELECT pt.*, COUNT(h.id) c FROM points pt "
                   "LEFT JOIN hazards h ON h.point_id=pt.id "
                   "GROUP BY pt.id ORDER BY c DESC, pt.code")
    else:
        points = q("SELECT pt.*, COUNT(h.id) c FROM points pt "
                   "LEFT JOIN hazards h ON h.point_id=pt.id "
                   "WHERE pt.team_id=? GROUP BY pt.id ORDER BY c DESC, pt.code",
                   (u["team_id"],))
    if u["role"] == "manager":
        by_team = q(
            "SELECT tm.name, COUNT(h.id) c FROM hazards h "
            "JOIN points pt ON h.point_id=pt.id JOIN teams tm ON pt.team_id=tm.id "
            "WHERE tm.id=? GROUP BY tm.id", (u["team_id"],))
        today_m = metrics(today, today, u["team_id"])
        week_m = metrics(week_start, today, u["team_id"])
    else:
        by_team = q(
            "SELECT tm.name, COUNT(h.id) c FROM hazards h "
            "JOIN points pt ON h.point_id=pt.id JOIN teams tm ON pt.team_id=tm.id "
            "GROUP BY tm.id")
        today_m = metrics(today, today)
        week_m = metrics(week_start, today)
    return render_template("stats.html", today_m=today_m,
                           week_m=week_m, week_start=week_start,
                           points=points, by_team=by_team)


def duty_state(tasks, now=None):
    now = now or datetime.datetime.now()
    minutes = now.hour * 60 + now.minute
    for t in tasks:
        if t["status"] in ("pending", "overdue", "submitted", "need_supplement"):
            win = parse_window(t["window"])
            if win and win[0] <= minutes <= win[1]:
                return "执行中"
    return "空闲"


def staff_rows(users, today):
    rows = []
    for u in users:
        tasks = q("SELECT t.*, p.plan_date FROM tasks t JOIN plans p ON t.plan_id=p.id "
                  "WHERE t.assignee_id=? AND p.status='published' AND p.plan_date=? "
                  "ORDER BY t.seq", (u["id"], today))
        rows.append({"u": u, "state": duty_state(tasks), "today_tasks": tasks})
    return rows


@app.route("/admin/staff")
@login_required("admin")
def admin_staff():
    users = q("SELECT u.*, t.name AS team_name FROM users u LEFT JOIN teams t ON u.team_id=t.id "
              "WHERE u.role IN ('inspector','manager') ORDER BY t.code, u.id")
    return render_template("staff.html", staff=staff_rows(users, today_str()), scope="全部人员")


@app.route("/staff")
@login_required("manager")
def manager_staff():
    u = current_user()
    users = q("SELECT u.*, t.name AS team_name FROM users u LEFT JOIN teams t ON u.team_id=t.id "
              "WHERE u.role IN ('inspector','manager') AND u.team_id=? ORDER BY u.id", (u["team_id"],))
    return render_template("staff.html", staff=staff_rows(users, today_str()), scope="本队人员")


@app.route("/staff/<int:user_id>")
@login_required("admin", "manager")
def staff_detail(user_id):
    viewer = current_user()
    u = q1("SELECT u.*, t.name AS team_name FROM users u LEFT JOIN teams t ON u.team_id=t.id "
           "WHERE u.id=?", (user_id,))
    if not u:
        abort(404)
    if viewer["role"] == "manager" and u["team_id"] != viewer["team_id"]:
        abort(403)
    tasks = q("SELECT t.*, p.name AS plan_name, p.plan_date, pt.name AS point_name "
              "FROM tasks t JOIN plans p ON t.plan_id=p.id JOIN points pt ON t.point_id=pt.id "
              "WHERE t.assignee_id=? AND p.status='published' ORDER BY p.plan_date DESC, t.seq DESC LIMIT 50",
              (user_id,))
    today_tasks = [t for t in tasks if t["plan_date"] == today_str()]
    return render_template("staff_detail.html", u=u, tasks=tasks, today_tasks=today_tasks,
                           state=duty_state(today_tasks))


@app.route("/api/version")
@login_required("admin", "manager", "inspector")
def api_version():
    u = current_user()
    parts = []
    for table, cols in (
        ("users", "id,name,role,team_id,active"),
        ("teams", "id,name,active"),
        ("points", "id,name,team_id,active"),
        ("plans", "id,status,plan_date,team_id"),
        ("tasks", "id,status,assignee_id,plan_id"),
        ("records", "id,status,task_id"),
        ("hazards", "id,status,assignee_id,due_at"),
    ):
        rows = q(f"SELECT {cols} FROM {table} ORDER BY id")
        parts.append(table + "|" + "|".join(
            ",".join(str(row[c]) for c in cols.split(",")) for row in rows))
    n = q1("SELECT COUNT(*) c, COALESCE(MAX(id),0) m, "
           "COALESCE(SUM(CASE WHEN to_user=? AND read=0 THEN 1 ELSE 0 END),0) unread "
           "FROM notifications", (u["id"],))
    parts.append("notifications|%s,%s,%s" % (n["c"], n["m"], n["unread"]))
    return {"version": hashlib.md5("".join(parts).encode("utf-8")).hexdigest()}


@app.errorhandler(403)
def forbidden(_e):
    return render_template("error.html", code=403,
                           message="当前账号无权访问该内容"), 403


@app.errorhandler(404)
def not_found(_e):
    return render_template("error.html", code=404,
                           message="内容不存在或已被移除"), 404


def serve():
    with app.app_context():
        init_db()
    host = os.environ.get("HOST", "0.0.0.0")
    port = int(os.environ.get("PORT", "5000"))
    threads = int(os.environ.get("THREADS", "8"))
    try:
        from waitress import serve as waitress_serve
    except ImportError:
        print("未安装 waitress，回退到 Flask 开发服务器（仅限本地调试，勿用于生产）。")
        app.run(host=host, port=port, debug=False, threaded=True)
        return
    print(f"Waitress 启动：http://{host}:{port}，线程数 {threads}")
    waitress_serve(app, host=host, port=port, threads=threads)


if __name__ == "__main__":
    serve()