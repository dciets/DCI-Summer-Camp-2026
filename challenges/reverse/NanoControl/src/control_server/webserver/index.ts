if (!process.env.SUPERUSER_TOKEN) {
  console.error("Error: SUPERUSER_TOKEN is not set");
  process.exit(1);
}

import express from "express";
import ExpressSession from "express-session";
import { api_router } from "./router/api_router";
import { join } from "node:path";
import { logs_router } from "./router/logs_router";
import { config_router } from "./router/config_router";
import swaggerUi from "swagger-ui-express";
import swaggerJSDoc from "swagger-jsdoc";

const HOST = process.env.HOST ?? "0.0.0.0";
const PORT = Number(process.env.PORT ?? 8080);
const SERVER_ROOT = __dirname;
const FRONTEND_ROOT = join(SERVER_ROOT, "frontend");
const swaggerDocument = swaggerJSDoc({
  definition: {
    openapi: "3.0.0",
    info: {
      title: "NanoControl API",
      version: "1.0.0",
    },
  },
  apis: [join(SERVER_ROOT, "router", "*.ts")],
});

const app = express();

app.use(
  ExpressSession({
    secret: Math.random().toString(36).substring(2),
    resave: false,
    saveUninitialized: false,
    cookie: {
      httpOnly: true,
      maxAge: 60 * 60 * 1000, // 1 hour
      sameSite: "strict",
    },
  }),
);

app.use(express.json());

app.use((req, res, next) => {
  if (req.path === "/index.html" && !req.session.loggedIn) {
    res.redirect("/signin");
    return;
  }

  next();
});

app.use(express.static(FRONTEND_ROOT, { index: false }));

app.get("/signin", (req, res) => {
  res.sendFile(join(FRONTEND_ROOT, "signin.html"));
});

app.use((req, res, next) => {
  if (
    req.path === "/api/sign_in" ||
    req.path === "/api/healthcheck" ||
    req.session.loggedIn
  ) {
    next();
    return;
  }

  if (req.path.startsWith("/api/")) {
    res.status(401).json({
      success: false,
      error: "Authentication required",
    });
    return;
  }

  if (req.path !== "/signin") {
    res.redirect("/signin");
    return;
  }

  next();
});
app.get("/docs.json", (req, res) => {
  res.json(swaggerDocument);
});
app.use(
  "/docs",
  swaggerUi.serve,
  swaggerUi.setup(swaggerDocument, {
    swaggerOptions: {
      supportedSubmitMethods: [],
    },
  }),
);
app.get(["/", "/index.html"], (req, res) => {
  res.sendFile(join(FRONTEND_ROOT, "index.html"));
});

app.listen(PORT, HOST, () => {
  console.log(`NanoControl panel listening on http://${HOST}:${PORT}`);
});

app.use("/api", api_router.router);
app.use("/api/logs", logs_router.router);
app.use("/api/config", config_router.router);

export { SERVER_ROOT };
