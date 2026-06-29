"use strict";
var __importDefault = (this && this.__importDefault) || function (mod) {
    return (mod && mod.__esModule) ? mod : { "default": mod };
};
Object.defineProperty(exports, "__esModule", { value: true });
exports.SERVER_ROOT = void 0;
if (!process.env.SUPERUSER_TOKEN) {
    console.error("Error: SUPERUSER_TOKEN is not set");
    process.exit(1);
}
const express_1 = __importDefault(require("express"));
const express_session_1 = __importDefault(require("express-session"));
const api_router_1 = require("./router/api_router");
const node_path_1 = require("node:path");
const logs_router_1 = require("./router/logs_router");
const config_router_1 = require("./router/config_router");
const swagger_ui_express_1 = __importDefault(require("swagger-ui-express"));
const swagger_jsdoc_1 = __importDefault(require("swagger-jsdoc"));
const HOST = process.env.HOST ?? "0.0.0.0";
const PORT = Number(process.env.PORT ?? 8080);
const SERVER_ROOT = __dirname;
exports.SERVER_ROOT = SERVER_ROOT;
const FRONTEND_ROOT = (0, node_path_1.join)(SERVER_ROOT, "frontend");
const swaggerDocument = (0, swagger_jsdoc_1.default)({
    definition: {
        openapi: "3.0.0",
        info: {
            title: "NanoControl API",
            version: "1.0.0",
        },
    },
    apis: [(0, node_path_1.join)(SERVER_ROOT, "router", "*.ts")],
});
const app = (0, express_1.default)();
app.use((0, express_session_1.default)({
    secret: Math.random().toString(36).substring(2),
    resave: false,
    saveUninitialized: false,
    cookie: {
        secure: true,
        httpOnly: true,
        maxAge: 60 * 60 * 1000, // 1 hour
        sameSite: "strict",
    },
}));
app.use(express_1.default.json());
app.use((req, res, next) => {
    if (req.path === "/index.html" && !req.session.loggedIn) {
        res.redirect("/signin");
        return;
    }
    next();
});
app.use(express_1.default.static(FRONTEND_ROOT, { index: false }));
app.get("/signin", (req, res) => {
    res.sendFile((0, node_path_1.join)(FRONTEND_ROOT, "signin.html"));
});
app.use((req, res, next) => {
    if (req.path === "/api/sign_in" ||
        req.path === "/api/healthcheck" ||
        req.session.loggedIn) {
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
app.use("/docs", swagger_ui_express_1.default.serve, swagger_ui_express_1.default.setup(swaggerDocument, {
    swaggerOptions: {
        supportedSubmitMethods: [],
    },
}));
app.get(["/", "/index.html"], (req, res) => {
    res.sendFile((0, node_path_1.join)(FRONTEND_ROOT, "index.html"));
});
app.listen(PORT, HOST, () => {
    console.log(`NanoControl panel listening on http://${HOST}:${PORT}`);
});
app.use("/api", api_router_1.api_router.router);
app.use("/api/logs", logs_router_1.logs_router.router);
app.use("/api/config", config_router_1.config_router.router);
