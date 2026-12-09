"""SecurityAlertHandler: log an intrusion in DynamoDB and send an SNS e-mail."""
import json
import os
from datetime import datetime, timezone

import boto3

table = boto3.resource("dynamodb").Table(os.environ.get("TABLE_NAME", "SecurityEvents"))
sns = boto3.client("sns")
TOPIC_ARN = os.environ["TOPIC_ARN"]


def lambda_handler(event, context):
    print("Received event:", json.dumps(event))

    device = event.get("device", "unknown")
    source = event.get("source", "unknown")
    intrusion = bool(event.get("intrusion", False))
    timestamp = datetime.now(timezone.utc).isoformat()

    table.put_item(Item={
        "device": device,
        "timestamp": timestamp,
        "intrusion": intrusion,
        "source": source,
    })

    message = (
        "SECURITY ALERT\n\n"
        f"Device: {device}\n"
        f"Detected by: {source}\n"
        f"Time (UTC): {timestamp}\n"
    )
    sns.publish(TopicArn=TOPIC_ARN, Subject="Smart Home: intrusion detected", Message=message)

    return {"statusCode": 200, "body": "Alert sent and event logged"}
