import { McpServer } from "@modelcontextprotocol/server";
import { createMcpHandler } from "agents/mcp/server";
import { z } from "zod";

interface Env {
  MICROLINUX_BACKEND_STATE: string;
  MICROLINUX_GATEWAY_TOKEN?: string;
  MICROLINUX_BACKEND_URL?: string;
}

function unauthorized(): Response {
  return new Response("Unauthorized", {
    status: 401,
    headers: { "WWW-Authenticate": 'Bearer realm="MicroLinux MCP"' },
  });
}

function createServer(env: Env) {
  const server = new McpServer({
    name: "MicroLinux 64",
    version: "0.1.0",
  });

  server.registerTool(
    "micro_status",
    {
      title: "MicroLinux connection status",
      description:
        "Reports whether a MicroLinux guest bridge is configured. Does not claim a guest is running unless a real backend is connected.",
      inputSchema: {},
      annotations: { readOnlyHint: true, destructiveHint: false },
    },
    async () => ({
      content: [{
        type: "text",
        text: JSON.stringify({
          product: "MicroLinux 64",
          gateway: "online",
          guest: env.MICROLINUX_BACKEND_STATE === "connected" ? "backend-configured" : "not-connected",
          backendConfigured: Boolean(env.MICROLINUX_BACKEND_URL),
          terminalExecution: false,
          note: "The Cloudflare gateway is deployed independently from the Unkernel host. No guest execution bridge is configured yet.",
        }, null, 2),
      }],
    }),
  );

  server.registerTool(
    "micro_benchmark_latest",
    {
      title: "Latest MicroLinux benchmark",
      description:
        "Returns benchmark availability. It never substitutes Unkernel host benchmarks for MicroLinux shell measurements.",
      inputSchema: {},
      annotations: { readOnlyHint: true, destructiveHint: false },
    },
    async () => ({
      content: [{
        type: "text",
        text: JSON.stringify({
          microLinuxShell: "not-measured",
          executableBytes: null,
          executableLimitBytes: 65536,
          bootTimeMs: null,
          residentMemoryMiB: null,
          commandLatencyMs: null,
          note: "No MicroLinux binary build or guest benchmark has been run yet.",
        }, null, 2),
      }],
    }),
  );

  server.registerTool(
    "micro_exec",
    {
      title: "Execute a MicroLinux command",
      description:
        "Reserved for a future authenticated guest bridge. Currently disabled; no command is forwarded to a host or guest.",
      inputSchema: {
        command: z.string().min(1).max(256),
      },
      annotations: {
        readOnlyHint: false,
        destructiveHint: true,
        openWorldHint: false,
      },
    },
    async () => ({
      isError: true,
      content: [{
        type: "text",
        text: "Terminal execution is disabled: the Unkernel host-to-guest bridge has not been implemented or authenticated.",
      }],
    }),
  );

  return server;
}

export default {
  async fetch(request: Request, env: Env, ctx: ExecutionContext): Promise<Response> {
    const url = new URL(request.url);
    if (url.pathname === "/health") {
      return Response.json({
        service: "microlinux64-mcp",
        status: "ok",
        guest: "not-connected",
      });
    }

    if (url.pathname !== "/mcp") {
      return new Response("Not found", { status: 404 });
    }

    // Optional bearer protection. Configure MICROLINUX_GATEWAY_TOKEN as a
    // Worker secret before exposing non-public operational metadata.
    if (env.MICROLINUX_GATEWAY_TOKEN) {
      const supplied = request.headers.get("authorization");
      if (supplied !== `Bearer ${env.MICROLINUX_GATEWAY_TOKEN}`) {
        return unauthorized();
      }
    }

    return createMcpHandler(() => createServer(env))(request, env, ctx);
  },
} satisfies ExportedHandler<Env>;
