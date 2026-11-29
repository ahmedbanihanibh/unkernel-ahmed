# MicroLinux ChatGPT app

Target hosting: Cloudflare Workers. The MCP gateway implementation lives in
`micro/cloudflare-worker/`.

## Architecture

```
ChatGPT Apps SDK / MCP client
          |
          | HTTPS Streamable HTTP (/mcp)
          v
Cloudflare Worker: microlinux64-mcp
          |
          | authenticated narrow host bridge (not implemented yet)
          v
Unkernel host process
          |
          | existing guest TTY transport
          v
Linux guest / MicroLinux shell
```

The Worker currently provides `micro_status`, `micro_benchmark_latest`,
and a deliberately disabled `micro_exec`. It does not pretend a guest is
connected and does not return fabricated benchmark measurements.

## Security boundaries

- Never expose a raw guest TTY or host shell to the public internet.
- Keep terminal execution disabled until a separate authenticated bridge
  exists and has been security-tested.
- Add command allowlisting, user authorization, audit logs, rate limits,
  timeouts, output limits, and explicit confirmation for mutating actions.
- Store credentials as Cloudflare Worker secrets, never in source control.

## Manual deploy

See `micro/cloudflare-worker/README.md`. Deployment uses Wrangler manually;
this project does not add GitHub Actions or GitHub CI.

## ChatGPT availability

Connect the deployed public HTTPS MCP endpoint ending in `/mcp` using
ChatGPT's custom MCP app setup, subject to account/workspace permissions.
Public app-directory submission is a separate OpenAI review process.
