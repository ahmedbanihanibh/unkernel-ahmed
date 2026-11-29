# MicroLinux 64 — Cloudflare MCP gateway

This is the first Cloudflare Workers deployment unit for the MicroLinux
ChatGPT app. It exposes a minimal MCP server over Streamable HTTP at
`/mcp`, plus `/health`.

## Important current boundary

The Worker is a gateway scaffold, **not yet connected to a running Unkernel
host or Linux guest**. It exposes truthful read-only status and benchmark
availability tools. `micro_exec` is deliberately disabled. Do not expose a
raw TTY, shell port, host process, or arbitrary command execution to the
internet.

A separate authenticated host-side bridge is required before terminal
execution can be enabled. The bridge must use a narrow protocol, strict
command authorization, output/time limits, and auditable mutating actions.
Do not point `MICROLINUX_BACKEND_URL` at a raw shell or TTY endpoint.

## Requirements

- Node.js 18+ (Node.js 22 LTS recommended)
- Cloudflare account with Workers enabled
- Wrangler authenticated with `npx wrangler login`

## Local development

From this directory:

```sh
npm install
npm run typecheck
npm run dev
```

Check `http://localhost:8787/health`. Use MCP Inspector against
`http://localhost:8787/mcp` to test initialize, tool discovery, and the
read-only tools.

## Deploy manually — no GitHub Actions or CI

```sh
npx wrangler login
npx wrangler deploy
```

Wrangler prints the actual `workers.dev` URL. The MCP endpoint is that URL
plus `/mcp`. Never invent or assume the account subdomain.

Optional gateway authentication:

```sh
npx wrangler secret put MICROLINUX_GATEWAY_TOKEN
```

Enter a long random token when prompted. Store it securely. Configure the
same bearer credential in the ChatGPT connection only if the ChatGPT custom
MCP connection supports the chosen auth mode.

## ChatGPT connection

After a successful deployment, add a custom MCP server in ChatGPT using the
real HTTPS endpoint ending in `/mcp`. Account/workspace plan and admin
permissions apply. See OpenAI's current custom MCP server instructions.

## Next implementation milestone

Implement and deploy the Unkernel host bridge separately. It must connect to
the existing supported guest TTY transport without exposing that transport
publicly. Then add authenticated read-only filesystem and benchmark tools.
Enable `micro_exec` only after command policy, identity, audit, timeout,
rate-limit, and confirmation tests pass.

## Manual validation checklist

- [ ] `npm install`
- [ ] `npm run typecheck`
- [ ] `npx wrangler dev`
- [ ] `GET /health` returns 200
- [ ] `POST /mcp` MCP initialize succeeds
- [ ] `micro_status` reports guest not connected
- [ ] `micro_benchmark_latest` reports not measured
- [ ] `micro_exec` remains disabled
- [ ] `npx wrangler deploy`
- [ ] Production health and MCP Inspector tests pass
- [ ] Connect the actual Unkernel host bridge
