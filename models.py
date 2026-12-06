from pydantic import BaseModel
from typing import Optional

class RegisterData(BaseModel):
    name: str
    email: str
    password: str
    pet_name: str


class LoginData(BaseModel):
    email: str
    password: str


class SensorData(BaseModel):
    pet_id: str = "PawNexa-Pet"
    device_token: Optional[str] = None
    temperature: Optional[float] = None
    humidity: Optional[float] = None
    activity: Optional[float] = None
    acceleration: Optional[float] = None
    latitude: Optional[float] = None
    longitude: Optional[float] = None


