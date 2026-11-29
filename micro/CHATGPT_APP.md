# MicroLinux ChatGPT app: integration and deployment plan

## What the app is

The ChatGPT app is a control/observability client for a running MicroLinux
instance. It is not the Linux kernel, the Unkernel browser runtime, or the
64 KiB shell binary. Those remain separate deliverables.

## Required architecture

```
ChatGPT app (Apps SDK widget)
        |
        | MCP over HTTPS (/mcp), authenticated
        v
MicroLinux MCP gateway (Node.js 24+)
        |
        | authenticated, narrow host-side API
        v
Unkernel host process / SDK instance
        |
        | existing guest TTY/vsock channel
        v
Linux guest running ml64sh
```

The existing guest base shell starts `kwbox tty serve` for host terminal
sessions. That is a guest-side TTY transport, not an internet-facing MCP
endpoint. Do not expose the guest TTY or a raw shell port directly to the
internet. The gateway must authenticate callers, validate command requests,
apply an explicit command policy, limit output and execution time, and log
mutating operations.

## Initial MCP tool contract

Read-only tools first:
- `micro_status`: instance state, kernel/build identifiers, uptime and memory
- `micro_benchmark_latest`: most recent benchmark metadata and results
- `micro_list_files`: list a path under an explicitly configured workspace
- `micro_read_file`: read a bounded file under that workspace

Only after authentication and safety review:
- `micro_exec`: execute a command through the host's supported guest exec/TTY
  API, with a strict allowlist, timeout, output cap and explicit confirmation
  for filesystem mutations or shutdown/reboot.

The app must never accept arbitrary host shell commands, expose host paths,
or pass untrusted model-generated text directly to a host shell.

## ChatGPT UI

The widget can provide a terminal-style transcript, command input, connection
status, and benchmark panels. The widget sends tool calls through the MCP Apps
host bridge; it does not run a Linux kernel in the ChatGPT iframe.

## Deployment requirements

1. A running Unkernel host instance and a stable, authenticated host-side API.
2. A Node.js 24+ MCP gateway with a public HTTPS endpoint ending in `/mcp`,
   or a supported secure tunnel during development.
3. App metadata, privacy policy, authentication configuration, and UI CSP.
4. Manual MCP Inspector tests, then ChatGPT app connection tests.
5. For public distribution, complete the OpenAI app submission and review
   process. A successful private connection is not public directory approval.

## Current status

Architecture only. The MCP gateway and widget have not been implemented,
hosted, or connected to a running guest. No deployment URL or benchmark data
is fabricated. We need the target hosting environment and a reachable
Unkernel host instance before a real deployment can be completed.
