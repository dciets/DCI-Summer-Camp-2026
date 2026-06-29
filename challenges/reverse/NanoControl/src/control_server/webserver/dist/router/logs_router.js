"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
exports.logs_router = exports.LogsRouter = void 0;
const express_1 = require("express");
const logs_controller_1 = require("../controllers/logs_controller");
class LogsRouter {
    _router;
    _logs_controller;
    get logs_controller() {
        return this._logs_controller;
    }
    get router() {
        return this._router;
    }
    constructor() {
        this._logs_controller = logs_controller_1.logs_controller;
        this._router = (0, express_1.Router)();
        this.init();
    }
    /**
     * @openapi
     * /api/logs/{source}:
     *   get:
     *     summary: Get logs for a source
     *     tags:
     *       - Logs
     *     parameters:
     *       - in: path
     *         name: source
     *         required: true
     *         schema:
     *           type: string
     *         description: Log source name
       *     responses:
       *       200:
       *         description: Log lines for the source
       *         content:
       *           application/json:
       *             schema:
       *               type: object
       *               properties:
       *                 success:
       *                   type: boolean
       *                 data:
       *                   type: array
       *                   items:
       *                     type: string
       *                 error:
       *                   type: string
       */
    async logs(req, res, next) {
        const source = req.params.source;
        const result = await this._logs_controller.logs(source);
        return res.json(result);
    }
    /**
     * @openapi
     * /api/logs/sources:
     *   get:
     *     summary: List available log sources
     *     tags:
     *       - Logs
       *     responses:
       *       200:
       *         description: Available log source names
       *         content:
       *           application/json:
       *             schema:
       *               type: object
       *               properties:
       *                 success:
       *                   type: boolean
       *                 data:
       *                   type: array
       *                   items:
       *                     type: string
       */
    async get_log_sources(req, res, next) {
        const result = this._logs_controller.get_log_sources();
        return res.json(result);
    }
    /**
     * @openapi
     * /api/logs/sources:
     *   post:
     *     summary: Add a directory as a log source
     *     tags:
     *       - Logs
     *     requestBody:
     *       required: true
     *       content:
     *         application/json:
     *           schema:
     *             type: object
     *             required:
     *               - name
     *               - description
     *               - directory_path
     *               - file_extension
     *             properties:
     *               name:
     *                 type: string
     *               description:
     *                 type: string
     *               directory_path:
     *                 type: string
     *               file_extension:
     *                 type: string
     *                 example: ".log"
     *     responses:
     *       200:
     *         description: Log source add result
     *         content:
     *           application/json:
     *             schema:
     *               type: object
     *               properties:
     *                 success:
     *                   type: boolean
     *                 error:
     *                   type: string
     */
    async add_source(req, res, next) {
        const log_source = req.body;
        const result = await this._logs_controller.add_source(log_source);
        return res.json(result);
    }
    init() {
        this._router.get("/sources", this.get_log_sources.bind(this));
        this._router.get("/:source", this.logs.bind(this));
        this._router.post("/sources", this.add_source.bind(this));
    }
}
exports.LogsRouter = LogsRouter;
exports.logs_router = new LogsRouter();
exports.logs_router.init();
