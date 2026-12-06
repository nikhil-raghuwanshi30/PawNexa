from pathlib import Path
import sqlite3

DB_FILE = Path(__file__).resolve().parent / "pawnexa.db"

def get_db():
    conn = sqlite3.connect(DB_FILE)
    conn.row_factory = sqlite3.Row
    return conn


def init_db():
    with get_db() as conn:
        conn.execute("""CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            email TEXT NOT NULL UNIQUE COLLATE NOCASE,
            password_salt TEXT NOT NULL,
            password_hash TEXT NOT NULL,
            created_at TEXT NOT NULL
        )""")
        conn.execute("""CREATE TABLE IF NOT EXISTS pets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL,
            pet_name TEXT NOT NULL,
            device_token TEXT NOT NULL UNIQUE,
            FOREIGN KEY(user_id) REFERENCES users(id)
        )""")
        conn.execute("""CREATE TABLE IF NOT EXISTS readings (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            pet_id TEXT,
            owner_id INTEGER,
            temperature REAL,
            humidity REAL,
            activity REAL,
            acceleration REAL,
            latitude REAL,
            longitude REAL,
            recorded_at TEXT
        )""")
        cols = {row["name"] for row in conn.execute("PRAGMA table_info(readings)").fetchall()}
        if "owner_id" not in cols:
            conn.execute("ALTER TABLE readings ADD COLUMN owner_id INTEGER")
        conn.commit()


