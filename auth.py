from fastapi import APIRouter, Request, HTTPException
from fastapi.responses import HTMLResponse
from pathlib import Path
from datetime import datetime, timezone
import re
import secrets
import sqlite3
from database import get_db
from security import current_user, hash_password, verify_password
from models import RegisterData, LoginData

router = APIRouter()
LOGIN_HTML = (Path(__file__).resolve().parent / "login.html").read_text(encoding="utf-8")

@router.get("/login", response_class=HTMLResponse)
@router.get("/register", response_class=HTMLResponse)
def auth_page():
    return LOGIN_HTML


@router.post("/api/register")
def register(data: RegisterData, request: Request):
    name, email, password, pet_name = data.name.strip(), data.email.strip().lower(), data.password, data.pet_name.strip()
    if len(name) < 2 or not re.fullmatch(r"[^@\s]+@[^@\s]+\.[^@\s]+", email):
        raise HTTPException(status_code=400, detail="Enter a valid name and email address")
    if len(password) < 8:
        raise HTTPException(status_code=400, detail="Password must contain at least 8 characters")
    if not pet_name:
        raise HTTPException(status_code=400, detail="Enter your pet's name")
    salt, hashed = hash_password(password)
    token = secrets.token_urlsafe(32)
    try:
        with get_db() as conn:
            cur = conn.execute("INSERT INTO users(name,email,password_salt,password_hash,created_at) VALUES(?,?,?,?,?)", (name,email,salt,hashed,datetime.now(timezone.utc).isoformat()))
            user_id = cur.lastrowid
            conn.execute("INSERT INTO pets(user_id,pet_name,device_token) VALUES(?,?,?)", (user_id,pet_name,token))
            conn.commit()
    except sqlite3.IntegrityError:
        raise HTTPException(status_code=409, detail="An account with this email already exists")
    request.session.clear()
    request.session["user_id"] = user_id
    return {"status":"created"}


@router.post("/api/login")
def login(data: LoginData, request: Request):
    with get_db() as conn:
        user = conn.execute("SELECT * FROM users WHERE email=? COLLATE NOCASE", (data.email.strip(),)).fetchone()
    if not user or not verify_password(data.password, user["password_salt"], user["password_hash"]):
        raise HTTPException(status_code=401, detail="Incorrect email or password")
    request.session.clear()
    request.session["user_id"] = user["id"]
    return {"status":"success"}


@router.post("/api/logout")
def logout(request: Request):
    request.session.clear()
    return {"status":"logged_out"}


@router.get("/api/me")
def me(request: Request):
    user = current_user(request)
    with get_db() as conn:
        pet = conn.execute("SELECT pet_name,device_token FROM pets WHERE user_id=? ORDER BY id LIMIT 1", (user["id"],)).fetchone()
    return {"name":user["name"],"email":user["email"],"pet_name":pet["pet_name"] if pet else "Pet","device_token":pet["device_token"] if pet else ""}

