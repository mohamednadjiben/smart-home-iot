"""EnvAPI: return the readings of the last N hours as JSON (?hours=6)."""
import json
import time
from datetime import datetime, timezone

import boto3
from boto3.dynamodb.conditions import Key

table = boto3.resource("dynamodb", region_name="us-east-1").Table("EnvReadings")


def lambda_handler(event, context):
    qs = event.get("queryStringParameters") or {}
    hours = float(qs.get("hours", "6"))
    since = int(time.time() - hours * 3600)

    kwargs = dict(KeyConditionExpression=Key("device").eq("EnvSensor01") & Key("ts").gt(since))
    items = []
    while True:
        r = table.query(**kwargs)
        items += r["Items"]
        if "LastEvaluatedKey" not in r:
            break
        kwargs["ExclusiveStartKey"] = r["LastEvaluatedKey"]

    out = [{
        "time": datetime.fromtimestamp(int(i["ts"]), timezone.utc).isoformat(),
        "temperature": float(i.get("temperature", 0)),
        "humidity": float(i.get("humidity", 0)),
        "smoke_level": float(i.get("smoke_level", 0)),
        "smoke": 1 if i.get("smoke") else 0,
    } for i in items]

    return {"statusCode": 200, "headers": {"Content-Type": "application/json"},
            "body": json.dumps(out)}
