# PawNexa — Smart Pet Monitoring

Requires Python 3.10 or newer. Open a terminal in this folder.

```bash
python -m pip install -r requirements.txt
python3 project3.py
#for mac
pip install -r requirements.txt
python3 project3.py
```

Open http://localhost:8000 in your browser. On macOS use `python3` if needed. Only project3.py needs to be run.

## Structure
- project3.py: application entry point and dashboard route
- database.py: SQLite connection and schema
- security.py: password hashing and session authentication
- models.py: request models
- auth.py: registration, login, logout and account API
- sensors.py: device data ingestion, latest readings and history
- login.html and dashboard.html: original user interfaces
- pawnexa.db: original database (may contain private account/device information; do not publish)

The original routes and interfaces are retained. For deployment, configure PAWNEXA_SESSION_SECRET and HTTPS; the defaults are for local development.
