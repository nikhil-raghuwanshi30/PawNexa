from fastapi import APIRouter, Request, Header, HTTPException
from typing import Optional
from datetime import datetime, timezone
from database import get_db
from security import current_user
from models import SensorData

router = APIRouter()

@router.post("/api/sensor-data")
def receive_sensor_data(data: SensorData, x_device_token: Optional[str] = Header(default=None)):
    token = x_device_token or data.device_token
    if not token:
        raise HTTPException(status_code=401, detail="Missing device token")
    with get_db() as conn:
        pet = conn.execute("SELECT user_id,pet_name FROM pets WHERE device_token=?", (token,)).fetchone()
        if not pet:
            raise HTTPException(status_code=401, detail="Invalid device token")
        conn.execute("""INSERT INTO readings(owner_id,pet_id,temperature,humidity,activity,acceleration,latitude,longitude,recorded_at)
            VALUES(?,?,?,?,?,?,?,?,?)""", (pet["user_id"],pet["pet_name"],data.temperature,data.humidity,data.activity,data.acceleration,data.latitude,data.longitude,datetime.now(timezone.utc).isoformat()))
        conn.commit()
    return {"status":"success"}


@router.get("/api/latest")
def latest_data(request: Request):
    user = current_user(request)
    with get_db() as conn:
        row = conn.execute("SELECT * FROM readings WHERE owner_id=? ORDER BY id DESC LIMIT 1", (user["id"],)).fetchone()
    if row is None:
        return {"connected":False}
    result = dict(row)
    recorded = datetime.fromisoformat(result["recorded_at"])
    if recorded.tzinfo is None:
        recorded = recorded.replace(tzinfo=timezone.utc)
    result["connected"] = (datetime.now(timezone.utc)-recorded).total_seconds() <= 20
    return result


@router.get("/api/history")
def history(request: Request):
    user = current_user(request)
    with get_db() as conn:
        rows = conn.execute("SELECT * FROM readings WHERE owner_id=? ORDER BY id DESC LIMIT 30", (user["id"],)).fetchall()
    return [dict(row) for row in reversed(rows)]

