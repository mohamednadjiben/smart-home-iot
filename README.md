# Smart Home IoT: Security and Environment Monitoring

A simulated smart home built end to end: one ESP32 (Wokwi) publishes security and environment data over MQTT/TLS to AWS, which stores it, sends e-mail alerts and feeds Grafana dashboards.

Master 2 SDSI, Cloud & IoT module, 2025/2026.
## Demo

https://github.com/user-attachments/assets/95c1b55c-c0df-4d1e-a4ab-9d0331082f78


[Higher quality version](docs/videos/smart-home-demo-hq.mp4)
## Architecture

```mermaid
flowchart LR
  ESP[ESP32 in Wokwi] -- MQTT over TLS 8883 --> IOT[AWS IoT Core]
  IOT -- IntrusionRule --> SEC[SecurityAlertHandler]
  IOT -- EnvRule --> ENV[EnvProcessor]
  SEC --> D1[(SecurityEvents)]
  ENV --> D2[(EnvReadings)]
  SEC --> SNS[SNS e-mail]
  ENV --> SNS
  D2 --> MET[EnvMetrics] --> PROM[Prometheus] --> GRAF[Grafana on EC2]
  D2 --> API[EnvAPI] --> GRAF
  API --> SIRI[iPhone Shortcut / Siri]
```

| Subsystem | Sensors | Alert condition | MQTT topic |
|---|---|---|---|
| Security | PIR (GPIO 27), door switch (GPIO 26), LED (GPIO 25) | motion or door open | `home/security/intrusion` |
| Environment | DHT22 (GPIO 15), gas sensor (GPIO 34), LED (GPIO 33) | temperature ≥ 35 °C or smoke ≥ 40 % | `home/environment/data` |

## Repository layout

```
firmware/     ESP32 sketch and Wokwi circuit
cloud/lambda/ AWS Lambda functions (Python)
monitoring/   Prometheus + Grafana (Docker Compose, for EC2)
network/      Cisco Packet Tracer home network
docs/         Final report and screenshots
```

## Setup

All AWS resources are in `us-east-1`.

### 1. AWS

1. **IoT Core:** create the Thing `SecuritySensor01` with a certificate and a policy. Download the certificate, private key and Amazon Root CA 1.
2. **DynamoDB:** create `SecurityEvents` (partition key `device` String, sort key `timestamp` String) and `EnvReadings` (partition key `device` String, sort key `ts` Number).
3. **SNS:** create two *Standard* topics, `SecurityAlerts` and `EnvAlerts`, and confirm an e-mail subscription for each.
4. **Lambda:** create the four functions below. The execution role needs access to DynamoDB and SNS (`LabRole` on AWS Academy).

| Function | File | Environment variables |
|---|---|---|
| SecurityAlertHandler | `security_alert_handler.py` | `TOPIC_ARN`, `TABLE_NAME` |
| EnvProcessor | `env_processor.py` | `TOPIC_ARN`, `TABLE_NAME`, `TEMP_MAX`, `SMOKE_MAX` |
| EnvMetrics | `env_metrics.py` | none (needs a Function URL) |
| EnvAPI | `env_api.py` | none (needs a Function URL) |

5. **IoT rules**, each with its Lambda action:

```sql
-- IntrusionRule -> SecurityAlertHandler
SELECT *, topic() AS topic FROM 'home/security/intrusion' WHERE intrusion = true
-- EnvRule -> EnvProcessor
SELECT * FROM 'home/environment/data'
```

### 2. Firmware (Wokwi)

1. Create an ESP32 project on [wokwi.com](https://wokwi.com) and add `sketch.ino`, `diagram.json` and `libraries.txt` from `firmware/`.
2. Add a `secrets.h` based on `secrets.example.h` with your endpoint and certificates. Keep that Wokwi project private.
3. Start the simulation and watch `home/#` in the AWS MQTT test client.

![Wokwi circuit](docs/images/wokwi-circuit.png)

### 3. Monitoring (EC2)

1. Set your EnvMetrics Function URL host in `monitoring/prometheus.yml`.
2. Launch an Amazon Linux 2023 instance (t3.small) with `ec2-user-data.sh` as user data. Open ports 22 and 3000 to your IP only.
3. Copy the folder and start the stack:

```bash
scp -i key.pem -r monitoring ec2-user@<PUBLIC_IP>:~
ssh -i key.pem ec2-user@<PUBLIC_IP>
cd monitoring
cp .env.example .env && nano .env    # set the Grafana password
docker compose up -d
```

4. Open `http://<PUBLIC_IP>:3000` (user `admin`), then *Dashboards > Smart Home*.

The live Prometheus dashboard is provisioned automatically. The history dashboard (Infinity plugin + EnvAPI) shown below is not included in this repository.

![Live dashboard](docs/images/grafana-live.png)
![History dashboard](docs/images/grafana-history.png)

## Network design

Open `network/smart-home-network.pkt` in Cisco Packet Tracer. It uses VLAN 10 (security, `192.168.10.0/24`) and VLAN 30 (environment, `192.168.30.0/24`). It documents the home network and is not connected to the Wokwi simulation.

![Packet Tracer topology](docs/images/packet-tracer-topology.png)

## Security notes

This is a lab project. The IoT policy used in testing allowed `*` on `*`, and the Lambda Function URLs use no authentication. In production, apply least privilege and protect the URLs.

## Documentation

See the [final report](docs/final-report.pdf) (credentials and account details redacted).

## Authors

Redjem Mohamed Nedjem Eddine, Benmerzoug Mohamed Nadji, Laib Salim

## License

[MIT](LICENSE)
