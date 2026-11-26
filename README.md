<!--
  OS-Labs README
  Replace any placeholder links or badges as needed.
-->

<div align="center">

# 🖥️ Operating Systems Labs

**A collection of university lab assignments exploring how operating systems work under the hood.**

[![C++](https://img.shields.io/badge/C++-79.7%25-00599C?logo=cplusplus&logoColor=white)](Lab4)
[![Shell](https://img.shields.io/badge/Shell-13.1%25-4EAA25?logo=gnubash&logoColor=white)](Lab2)
[![Make](https://img.shields.io/badge/Make-5.0%25-D24939)](Lab2)
[![C](https://img.shields.io/badge/C-2.2%25-A8B9CC?logo=c&logoColor=white)](Lab3)

[**Explore Labs**](#-lab-overview) · [**Getting Started**](#-getting-started) · [**Repository Structure**](#-repository-structure)

</div>

---

## 🧭 About This Repository

This repository contains my university Operating Systems laboratory assignments. The labs demonstrate practical concepts including process management, shell scripting, operating system utilities, inter-process communication, and concurrent programming.

The projects gradually move from system automation with Bash to low-level C++ programs built with Makefiles.

---

## 🧪 Lab Overview

| Lab | Topic | Highlights |
|:---:|---|---|
| [**Lab 2**](Lab2) | System Utilities & Automation | Antivirus shell scripts, daemon-style scheduling, cron jobs, and restoration utilities |
| [**Lab 3**](Lab3) | Custom Shell / Command Processing | C++ command parsing, tokenization, header-based implementation, and Make-based compilation |
| [**Lab 4**](Lab4) | Inter-Process Communication | Producer-consumer implementation using C++ concurrency and synchronization |

---

## 🛠️ Technologies

<div align="center">

| C++ | C | Bash | Make |
|:---:|:---:|:---:|:---:|
| 79.7% | 2.2% | 13.1% | 5.0% |

</div>

- **C++** — Core lab implementations and concurrent processes
- **C** — Low-level systems concepts
- **Shell** — Automation, scheduled tasks, and system utilities
- **Make** — Building and compiling projects

---

## 📁 Repository Structure

```text
OS-Labs/
├── Lab2/
│   ├── antivirus-cron.sh
│   ├── antivirusd.sh
│   ├── restore.sh
│   ├── Makefile
│   └── README.md
├── Lab3/
│   ├── command.cc
│   ├── command.h
│   ├── tokenizer.cc
│   ├── tokenizer.h
│   └── Makefile
└── Lab4/
    ├── producer.cpp
    ├── consumer.cpp
    └── Makefile
