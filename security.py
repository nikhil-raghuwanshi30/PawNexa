import hashlib
import secrets
import hmac
from fastapi import Request, HTTPException
from database import get_db

def hash_password(password: str, salt: bytes | None = None) -> tuple[str, str]:
    salt = salt or secrets.token_bytes(16)
    digest = hashlib.pbkdf2_hmac("sha256", password.encode("utf-8"), salt, 310000)
    return salt.hex(), digest.hex()


def verify_password(password: str, salt_hex: str, expected_hash: str) -> bool:
    _, actual = hash_password(password, bytes.fromhex(salt_hex))
    return hmac.compare_digest(actual, expected_hash)


def current_user(request: Request):
    user_id = request.session.get("user_id")
    if not user_id:
        raise HTTPException(status_code=401, detail="Please log in")
    with get_db() as conn:
        user = conn.execute("SELECT id,name,email FROM users WHERE id=?", (user_id,)).fetchone()
    if not user:
        request.session.clear()
        raise HTTPException(status_code=401, detail="Please log in")
    return user


