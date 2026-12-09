"""EnvMetrics: expose the latest reading in Prometheus text format."""
import boto3
from boto3.dynamodb.conditions import Key

table = boto3.resource("dynamodb", region_name="us-east-1").Table("EnvReadings")


def lambda_handler(event, context):
    r = table.query(KeyConditionExpression=Key("device").eq("EnvSensor01"),
                    ScanIndexForward=False, Limit=1)
    lines = []
    if r["Items"]:
        i = r["Items"][0]
        d = 'device="EnvSensor01"'

        def metric(name, help_text, value):
            lines.append(f"# HELP {name} {help_text}")
            lines.append(f"# TYPE {name} gauge")
            lines.append(f"{name}{{{d}}} {value}")

        metric("env_temperature_celsius", "Temperature in Celsius", float(i["temperature"]))
        metric("env_humidity_percent", "Relative humidity in percent", float(i["humidity"]))
        metric("env_smoke_level_percent", "Smoke sensor level in percent", float(i["smoke_level"]))
        metric("env_smoke_detected", "1 if smoke is detected", 1 if i.get("smoke") else 0)
        metric("env_last_reading_timestamp_seconds", "Unix time of the last reading", int(i["ts"]))

    return {"statusCode": 200,
            "headers": {"Content-Type": "text/plain; version=0.0.4"},
            "body": "\n".join(lines) + "\n"}
