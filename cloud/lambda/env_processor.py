"""EnvProcessor: store a reading and e-mail only when a new alarm appears."""
import json
import os
import time
from decimal import Decimal

import boto3
from boto3.dynamodb.conditions import Key

table = boto3.resource("dynamodb").Table(os.environ.get("TABLE_NAME", "EnvReadings"))
sns = boto3.client("sns")

TOPIC_ARN = os.environ["TOPIC_ARN"]
TEMP_MAX = float(os.environ.get("TEMP_MAX", "35"))
SMOKE_MAX = float(os.environ.get("SMOKE_MAX", "40"))


def get_alarms(item):
    """Return the set of active alarm reasons for a reading."""
    reasons = set()
    if float(item.get("temperature", 0)) >= TEMP_MAX:
        reasons.add("HIGH TEMPERATURE")
    if bool(item.get("smoke", False)) or float(item.get("smoke_level", 0)) >= SMOKE_MAX:
        reasons.add("SMOKE DETECTED")
    return reasons


def lambda_handler(event, context):
    item = json.loads(json.dumps(event), parse_float=Decimal)
    device = item.get("device", "EnvSensor01")
    item["device"] = device
    if "ts" not in item:
        item["ts"] = int(time.time())

    # Previous reading, to alert only when a NEW alarm appears
    prev = table.query(KeyConditionExpression=Key("device").eq(device),
                       ScanIndexForward=False, Limit=1)["Items"]
    prev_alarms = get_alarms(prev[0]) if prev else set()

    table.put_item(Item=item)

    new_alarms = get_alarms(item) - prev_alarms
    if not new_alarms:
        return {"stored": True, "alert": []}

    message = (
        "ENVIRONMENT ALERT\n\n"
        f"Device: {device}\n"
        f"Alarm: {', '.join(sorted(new_alarms))}\n"
        f"Temperature: {item.get('temperature')} C\n"
        f"Humidity: {item.get('humidity')} %\n"
        f"Smoke level: {item.get('smoke_level')} %\n"
    )
    sns.publish(TopicArn=TOPIC_ARN,
                Subject="Smart Home: " + ", ".join(sorted(new_alarms)),
                Message=message)
    return {"stored": True, "alert": sorted(new_alarms)}
