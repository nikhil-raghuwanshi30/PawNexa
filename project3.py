from fastapi import FastAPI, Request, HTTPException
from fastapi.responses import HTMLResponse, RedirectResponse
from starlette.middleware.sessions import SessionMiddleware
from pathlib import Path
import os
from database import init_db
from security import current_user
from auth import router as auth_router
from sensors import router as sensor_router

app = FastAPI(title="PawNexa")
app.add_middleware(
    SessionMiddleware,
    secret_key=os.environ.get("PAWNEXA_SESSION_SECRET", "replace-this-secret-before-deployment-9f7c2a1d"),
    same_site="lax",
    https_only=False
)

init_db()
app.include_router(auth_router)
app.include_router(sensor_router)
HTML = (Path(__file__).resolve().parent / "dashboard.html").read_text(encoding="utf-8")

@app.get("/", response_class=HTMLResponse)
def dashboard(request: Request):
    try:
        current_user(request)
    except HTTPException:
        return RedirectResponse("/login", status_code=303)
    return HTML


if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=8000)
