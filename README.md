# IoTNetworkManager  
### Secure IoT Network Management System (C, TCP, POSIX)

IoTNetworkManager is an **individual client–server project** that simulates the secure management of IoT devices within a local network.  
The application focuses on **low-level networking**, **concurrency**, **security**, and **real hardware integration**, closely resembling real-world IoT management systems.

---

## 🔹 Project Overview

The system is built around a **concurrent TCP server** that manages multiple users and IoT devices simultaneously.  
Users can authenticate securely, monitor connected devices, and send control commands, while the server enforces **access control and isolation** between different device groups.

As a bonus extension, the project integrates a **real ESP32 device**, demonstrating end-to-end communication between software and hardware.

---

## 🔹 Key Features

- Concurrent **TCP server** implemented in **C**
- **I/O multiplexing** using `select()` 
- Secure **user authentication** with encrypted credentials (**SHA-256**)
- **SQLite** database for users, devices, and session state
- **Role-Based Access Control (RBAC)** for sensitive operations
- Logical isolation of users and devices using `FAMILY_ID`
- Support for **multiple simultaneous users and IoT devices**
- **Real hardware integration** with ESP32 (WiFi-connected device)

---

## 🔹 System Architecture

The application follows a **client–server architecture** and includes three main components:

### 🖥 Server
- Manages all TCP connections (users and devices)
- Identifies client type (USER / DEVICE)
- Authenticates users against an SQLite database
- Encrypts and validates credentials using SHA-256
- Routes commands from users to authorized devices
- Prevents multiple simultaneous logins for the same user
- Enforces access control using RBAC and `FAMILY_ID`

### 👤 User Client (CLI)
- Command-line interface
- Non-blocking input/output using multiplexing
- Sends authentication data
- Interacts with IoT devices via server commands
- Displays confirmations and error messages

### 📡 IoT Device Client
- Automatically connects to the server
- Registers using `DEVICE_ID`, `TOKEN`, and `FAMILY_ID`
- Sends simulated sensor data
- Receives and executes configuration and control commands

---

## 🔹 Security & Access Control

- User credentials are stored **encrypted (SHA-256)** in the database
- Authentication is validated against **SQLite**
- Devices and users are grouped by `FAMILY_ID`
- Users can only interact with devices from their own group
- Administrative actions (network configuration, firmware updates) are restricted via **RBAC**

---

## 🔹 Supported Operations

After successful authentication, users can:

1. List connected IoT devices  
2. View device details  
3. Send commands to devices (e.g. ON / OFF)  
4. Configure device network settings *(ADMIN only)*  
5. Update device firmware *(ADMIN only)*  
6. Analyze device-generated data  
7. Logout  
8. Exit  

---

## 🔹 Real Hardware Integration (Bonus)

The project includes integration with a **real ESP32 device**:
- Connected to the server via **WiFi**
- Receives commands routed through the TCP server
- Controls a physical LED (ON / OFF)
- Demonstrated live during project evaluation

This extension validates the applicability of the system beyond simulation.

---

## 🔹 Technologies Used

- **C**
- **TCP/IP**
- **POSIX sockets**
- **select()** (I/O multiplexing)
- **SQLite**
- **OpenSSL (SHA-256)**
- **Linux**
- **ESP32**

---

## 🔹 Project Structure

```text
server.c        # TCP server and command handling
client.c        # User client (CLI)
db.c            # Database utilities (SQLite)
device01.c      # Simulated IoT device
device02.c      # Simulated IoT device
device03.c      # Simulated IoT device
