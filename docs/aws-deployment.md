# AWS Deployment Design for Distributed Personal Cloud Storage

This document describes the deployment architecture and operational plan for running the current distributed storage system on AWS EC2, without hard-coding secrets or modifying the existing application logic in this step.

## 1. Deployment architecture

### Target topology

- API layer: multiple EC2 instances running the `cloud-server` process behind an AWS Application Load Balancer (ALB)
- Storage layer: multiple EC2 instances running storage-node services, each with a local storage directory
- Metadata layer: Amazon RDS for PostgreSQL (or a managed PostgreSQL service in the same VPC)
- Backup layer: Amazon S3 for durable object backup
- Networking: VPC with private subnets for storage nodes and database, public subnets for the load balancer and API servers
- Observability: CloudWatch Logs + CloudWatch metrics + basic EC2 dashboards

### Logical flow

1. Clients connect to the ALB.
2. ALB forwards requests to healthy API nodes.
3. API servers validate auth and ownership rules.
4. Files are chunked and stored locally on the primary storage node.
5. Replica chunks are placed on a second healthy storage node.
6. Metadata is persisted in PostgreSQL.
7. Successful file or chunk writes are asynchronously backed up to S3.
8. Health checks and storage-node monitoring are performed independently from client traffic.

### Recommended AWS layout

- VPC
  - Public subnet A: ALB + API servers
  - Private subnet A: PostgreSQL
  - Private subnet B: storage nodes
  - Optional private subnet C: bastion / admin host
- Security Groups
  - ALB SG: allows inbound 80/443 from the internet
  - API SG: allows inbound from ALB only on the application port
  - Storage SG: allows API and internal storage-node traffic only
  - DB SG: allows PostgreSQL from API and storage services only
- IAM
  - EC2 instance roles for S3 access
  - Instance profile for API and storage-node services
  - No static S3 credentials in source or config

## 2. Required AWS resources

### Core infrastructure

- VPC with subnets and route tables
- Internet Gateway for public network access
- NAT Gateway or NAT instance if private services need outbound internet access
- Security Groups
- Application Load Balancer
- EC2 instances for API servers
- EC2 instances for storage nodes
- Amazon RDS for PostgreSQL
- Amazon S3 bucket
- CloudWatch Logs / metrics
- IAM roles and instance profiles
- Optional: CloudWatch alarm dashboards and basic autoscaling policies

### Recommended instance roles

- `cloud-api-role`
  - Permission to read/write S3 objects when configured
  - Permission to read metadata from PostgreSQL via private networking
- `cloud-storage-role`
  - Read/write access to assigned storage directories and S3 backup bucket
- `cloud-admin-role`
  - Only for deployment and operations, not for runtime API traffic

## 3. Required environment variables

The application should use environment variables or runtime config files outside Git. The project already contains a configuration pattern centered on environment variables in [src/storage/postgres_config.cpp](src/storage/postgres_config.cpp). The AWS deployment should standardize around the following names:

- `SERVER_HOST` — interface bind address or public-facing hostname for the API
- `SERVER_PORT` — API listening port
- `STORAGE_DIRECTORY` — local filesystem directory used by a storage node or server process
- `DATABASE_HOST` — PostgreSQL host
- `DATABASE_PORT` — PostgreSQL port
- `DATABASE_NAME` — PostgreSQL database name
- `DATABASE_USER` — PostgreSQL username
- `DATABASE_PASSWORD` — PostgreSQL password
- `S3_BUCKET` — target S3 bucket name for backup and object storage
- `AWS_REGION` — AWS region for S3 and metadata services
- `STORAGE_NODE_ID` — unique identifier for a storage node
- `STORAGE_NODE_PORT` — storage-node service port

### Recommended configuration pattern

- Local development: `.env.local` or a config file outside the repository
- AWS production: a secure config file mounted by systemd or a custom bootstrap script
- Never commit credentials to Git
- Prefer `AWS_ROLE_ARN`, instance role, or IRSA-style access patterns securely assigned by AWS

### Example template

See [docs/aws.env.example](docs/aws.env.example) for a placeholder-only environment examples file.

## 4. Network communication requirements

### Required connections

- Client → ALB → API server
- API server → PostgreSQL
- API server → storage-node API / health checks
- Storage node → PostgreSQL only when required by metadata publication
- Storage node → S3 only through the instance role / IAM-backed access
- Backup worker → S3 for asynchronous upload of file chunks and objects
- Health monitor → storage-node status endpoints

### Port model

- ALB: 80/443 from internet
- API Server: internal TCP port, for example 8080 or 9000
- Storage Node: internal port, for example 9001
- PostgreSQL: 5432 from API/storage subnets only
- Node health checks: TCP ping or lightweight health endpoint on storage-node port

### Internal requirements

- All services should bind to private interfaces unless explicitly required by external routing
- Storage nodes must be able to communicate with the API server for metadata and chunk placement updates
- The API server must not expose database credentials to the client side

## 5. Security requirements

### Security groups

- ALB SG
  - Inbound: 80, 443 from 0.0.0.0/0
  - Outbound: to API servers only
- API SG
  - Inbound: from ALB only on API port
  - Outbound: to PostgreSQL, storage nodes, and S3 endpoints
- Storage SG
  - Inbound: from API servers and other healthy storage nodes only
  - Outbound: to S3, DB if required, and internal metadata services
- DB SG
  - Inbound: PostgreSQL 5432 from API and storage-network subnets only

### Identity and access

- Use AWS IAM roles attached to EC2 instances instead of static credentials
- Do not put AWS access keys in source, config, or command history
- Restrict S3 object permissions to the minimum required bucket and prefix access
- Use VPC private subnets for PostgreSQL and storage nodes

### TLS and transport

- Use HTTPS on the public entry point when possible
- Encrypt traffic between API nodes, storage nodes, and metadata services if the service is not using private networking only
- Log failed auth, invalid token use, and rejected access attempts

### Secret handling

- Use environment variables or a secure runtime file mounted at boot
- Keep these outside Git
- Do not place secrets into shell history or package scripts

## 6. Deployment order

1. Create VPC, subnets, and route tables.
2. Create security groups.
3. Provision PostgreSQL in a private subnet.
4. Create the S3 bucket with versioning and lifecycle rules.
5. Create IAM roles and instance profiles.
6. Launch storage nodes and configure their local directories, IDs, and ports.
7. Launch API servers and configure service environment variables.
8. Configure the ALB and target groups.
9. Run health checks and confirm connectivity.
10. Deploy basic metadata and storage-node monitoring.
11. Run validation uploads and downloads.
12. Enable CloudWatch logs and dashboards.

## 7. EC2 setup

### Required packages

On each EC2 instance:

- build-essential or equivalent C++ toolchain
- cmake
- git
- curl and jq for diagnostics
- openssl development package if a later build needs it
- PostgreSQL client libraries if metadata queries are issued directly

Example package install:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake git curl jq ca-certificates
```

On Ubuntu/Debian, the AWS SDK for C++ is added later during the build step using the platform package manager or a vendored build.

### CMake build

From the project root:

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

The current project already includes a `CMakeLists.txt` and a local build pattern under [CMakeLists.txt](CMakeLists.txt).

## 8. Firewall and security-group requirements

### API server

- Allow inbound from the ALB on the service port
- Allow outbound to PostgreSQL on 5432
- Allow outbound to storage nodes for chunk transfer and failover checks
- Allow outbound to S3 via AWS-managed endpoints or NAT

### Storage node

- Allow inbound from the API layer and other storage nodes on the storage-node port
- Allow outbound to S3 for backup traffic
- Allow outbound to PostgreSQL only if direct metadata exchange is required
- Allow health probes from the management/monitoring layer

### PostgreSQL

- Allow inbound on 5432 only from the API server subnet and storage-node subnet
- Restrict to private VPC addresses only

## 9. Storage-node deployment

Each storage node should run as a separate EC2 instance or service with:

- unique `STORAGE_NODE_ID`
- unique `STORAGE_NODE_PORT`
- local `STORAGE_DIRECTORY`
- health-check endpoint enabled
- internal network access to the API tier

### Example runtime environment

```bash
export STORAGE_NODE_ID=node-01
export STORAGE_NODE_PORT=9001
export STORAGE_DIRECTORY=/var/lib/cloud-storage-node
export SERVER_HOST=10.0.2.10
export SERVER_PORT=8080
```

Run the node service as a background service or systemd unit, independent of the API logic.

## 10. Server deployment

The API server should run as a separate EC2 process or service with:

- `SERVER_HOST` set to the private interface or service bind address
- `SERVER_PORT` set to the API port
- PostgreSQL connection settings
- optional S3 bucket and region configuration for backup workers

### Example runtime environment

```bash
export SERVER_HOST=0.0.0.0
export SERVER_PORT=8080
export STORAGE_DIRECTORY=/var/lib/cloud-storage
export DATABASE_HOST=cloud-db.internal
export DATABASE_PORT=5432
export DATABASE_NAME=cloud_storage
export DATABASE_USER=app_user
export DATABASE_PASSWORD='<replace-with-secure-password>'
export S3_BUCKET=cloud-storage-backups
export AWS_REGION=us-east-1
```

Do not save secrets in shell history. Prefer a securely mounted env file or AWS Systems Manager Parameter Store / Secrets Manager.

## 11. Service startup

Use `systemd` for production service management.

Example service unit outline:

```ini
[Unit]
Description=Distributed Cloud Storage API
After=network.target

[Service]
Type=simple
EnvironmentFile=/etc/cloud-storage/api.env
ExecStart=/opt/cloud-storage/bin/cloud-server
Restart=on-failure
RestartSec=5
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
```

Storage-node service example:

```ini
[Unit]
Description=Cloud Storage Node
After=network.target

[Service]
Type=simple
EnvironmentFile=/etc/cloud-storage/node.env
ExecStart=/opt/cloud-storage/bin/cloud-node
Restart=on-failure
RestartSec=5
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
```

## 12. Logs

Use CloudWatch Logs or journald to capture:

- API request success/failure
- upload/download errors
- chunk verification failures
- metadata persistence errors
- storage-node health issues
- backup failures and retries
- authentication failures

### Linux log path examples

```bash
journalctl -u cloud-storage-api -f
journalctl -u cloud-storage-node -f
```

CloudWatch can aggregate the same logs for centralized metrics and alarms.

## 13. Basic troubleshooting

### API server is not reachable

- Confirm ALB target group health
- Check security groups for API port access
- Verify the process is listening on the configured port
- Confirm `SERVER_HOST` and `SERVER_PORT` are valid

### Database connection failures

- Verify private subnets and security groups
- Validate `DATABASE_HOST`, `DATABASE_PORT`, `DATABASE_NAME`, `DATABASE_USER`
- Confirm credentials are set via a secret store or mounted file

### Storage node is unhealthy

- Check the node health endpoint
- Verify `STORAGE_NODE_PORT` and `STORAGE_NODE_ID`
- Confirm the local directory exists and has write permission

### S3 backup failures

- Confirm IAM role is attached to the EC2 instance
- Verify bucket name and regional settings
- Check CloudWatch logs for transient vs fatal errors
- Ensure object uploads are retried asynchronously without blocking the primary storage flow

## 14. Follow-on design for application refactor

The project should be refactored in stages so the same binaries can run locally and in AWS without code duplication.

### Configuration refactor target

- Create a common configuration loader that reads environment variables first, then a local config file, then defaults
- Keep the default values safe and local-friendly
- Support both current local development values and AWS runtime values with the same binaries
- Add validation for required settings before process startup

### Object storage abstraction

Create a storage abstraction interface such as:

- `uploadObject()`
- `downloadObject()`
- `deleteObject()`
- `objectExists()`

Implementations should be behind an interface so the application does not depend on AWS APIs directly. The initial concrete backend can be a local file-backed implementation, and the AWS S3 backend is added later with the official AWS SDK for C++.

### Backup semantics

- Local distributed storage remains the primary source of truth
- S3 is a durable backup layer only
- Backup attempts must be asynchronous, non-blocking, and retryable
- Metadata should record whether backup succeeded, failed, or is pending
- Primary storage should remain consistent even when backup fails

### Authentication and authorization design

The next subsystem layer should separate authentication from storage logic:

- user registration
- login
- secure password hashing
- session/token issuance and validation
- per-user ownership checks
- authorization before every file operation

File sharing should support:

- `PRIVATE`
- `SHARED`
- `PUBLIC`

with permissions validated per operation.

### Content deduplication design

Content-based deduplication should use a cryptographic checksum to identify identical file content.

- keep separate metadata records per user
- maintain shared physical content references
- avoid duplicate data on disk when the same content is uploaded repeatedly
- delete physical data only when no references remain

### Resumable upload design

A resumable upload should track chunk state and missing chunks.

- identify uploaded chunk IDs
- resume only the missing chunks
- verify chunk checksums before final reconstruction
- reconstruct only when all chunk data is available

### AWS S3 backend design

Later implementation should:

- use the official AWS SDK for C++
- use IAM instance roles or IAM credentials through the EC2 runtime environment
- perform upload/download/delete/existence checks behind the storage interface
- catch AWS API errors cleanly and handle retryable failures separately
- keep AWS SDK code isolated behind the object-storage abstraction layer

## 15. Recommended next implementation order

1. Refactor config loading to support both local and AWS environments.
2. Add the object-storage abstraction and a local stub implementation.
3. Add S3 backend behind the same interface using the official AWS SDK for C++.
4. Add asynchronous backup worker and metadata backup status tracking.
5. Add authentication and authorization layers.
6. Add sharing and permission checks.
7. Add deduplication using checksum-based reference counting.
8. Add resumable upload tracking and reconstruction logic.
9. Add CloudWatch, health metrics, and load-testing scripts.

This order keeps the deployment model stable while the application grows from a local prototype into a production-grade AWS deployment.
