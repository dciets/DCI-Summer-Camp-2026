"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
exports.config_router = exports.ConfigRouter = void 0;
const express_1 = require("express");
const config_controller_1 = require("../controllers/config_controller");
class ConfigRouter {
    _router;
    _config_controller;
    get config_controller() {
        return this._config_controller;
    }
    get router() {
        return this._router;
    }
    constructor() {
        this._config_controller = config_controller_1.config_controller;
        this._router = (0, express_1.Router)();
        this.init();
    }
    /**
     * @openapi
     * /api/config/machine:
     *   post:
     *     summary: Add a machine configuration
     *     tags:
     *       - Config
     *     requestBody:
     *       required: true
     *       content:
     *         application/json:
     *           schema:
     *             type: object
     *             required:
     *               - machine_id
     *               - display_name
     *               - role
     *               - status
     *               - network_segments
     *               - service
     *               - resources
     *               - peers
     *               - logging
     *             properties:
     *               machine_id:
     *                 type: string
     *               display_name:
     *                 type: string
     *               role:
     *                 type: string
     *               status:
     *                 type: string
     *               network_segments:
     *                 type: array
     *                 items:
     *                   type: string
     *               service:
     *                 type: object
     *                 properties:
     *                   protocol:
     *                     type: string
     *                   listen_port:
     *                     type: integer
     *                   exposed:
     *                     type: boolean
     *               resources:
     *                 type: object
     *                 properties:
     *                   base_load_percent:
     *                     type: integer
     *                   cpu_limit_percent:
     *                     type: integer
     *                   memory_limit_mb:
     *                     type: integer
     *               peers:
     *                 type: array
     *                 items:
     *                   type: string
     *               logging:
     *                 type: object
     *                 required:
     *                   - sources
     *                   - level
     *                 properties:
     *                   sources:
     *                     type: array
     *                     items:
     *                       type: string
     *                   level:
     *                     type: string
     *     responses:
     *       200:
     *         description: Machine add result
     *         content:
     *           application/json:
     *             schema:
     *               type: object
     *               properties:
     *                 success:
     *                   type: boolean
     *                 data:
     *                   type: string
     *                 error:
     *                   type: string
     */
    async add_machine(req, res, next) {
        const result = this._config_controller.add_machine(req.body);
        return res.json(result);
    }
    /**
     * @openapi
     * /api/config/machine/{machine_id}:
     *   put:
     *     summary: Update a machine configuration
     *     tags:
     *       - Config
     *     parameters:
     *       - in: path
     *         name: machine_id
     *         required: true
     *         schema:
     *           type: string
     *         description: Machine identifier
     *     requestBody:
     *       required: true
     *       content:
     *         application/json:
     *           schema:
     *             type: object
     *             required:
     *               - display_name
     *               - role
     *               - status
     *             properties:
     *               display_name:
     *                 type: string
     *               role:
     *                 type: string
     *               status:
     *                 type: string
     *               network_segments:
     *                 type: array
     *                 items:
     *                   type: string
     *               service_protocol:
     *                 type: string
     *               service_listen_port:
     *                 type: integer
     *               service_exposed:
     *                 type: boolean
     *               base_load_percent:
     *                 type: integer
     *               cpu_limit_percent:
     *                 type: integer
     *               memory_limit_mb:
     *                 type: integer
     *               peers:
     *                 type: array
     *                 items:
     *                   type: string
     *               logging_sources:
     *                 type: array
     *                 items:
     *                   type: string
     *               logging_level:
     *                 type: string
     *     responses:
     *       200:
     *         description: Machine update result
     *         content:
     *           application/json:
     *             schema:
     *               type: object
     *               properties:
     *                 success:
     *                   type: boolean
     *                 data:
     *                   type: string
     *                 error:
     *                   type: string
     */
    async set_config(req, res, next) {
        const body = req.body;
        let machine_id = req.params.machine_id;
        if (!machine_id) {
            return res.json({
                success: false,
                error: "Missing machine_id",
            });
        }
        if (!this._config_controller.machine_configs[machine_id]) {
            return res.json({
                success: false,
                error: "Machine not found",
            });
        }
        if (!body.display_name) {
            return res.json({
                success: false,
                error: "Missing display_name",
            });
        }
        if (!body.role) {
            return res.json({
                success: false,
                error: "Missing role",
            });
        }
        if (!body.status) {
            return res.json({
                success: false,
                error: "Missing status",
            });
        }
        let config = {
            machine_id: machine_id,
            display_name: body.display_name,
            role: body.role,
            status: body.status,
            network_segments: body.network_segments || [],
            service: {
                protocol: body.service_protocol || "none",
                listen_port: body.service_listen_port || 0,
                exposed: body.service_exposed || false,
            },
            resources: {
                base_load_percent: body.base_load_percent || 10,
                cpu_limit_percent: body.cpu_limit_percent || 70,
                memory_limit_mb: body.memory_limit_mb || 512,
            },
            peers: body.peers || [],
            logging: {
                sources: body.logging_sources || [],
                level: body.logging_level || "info",
            },
        };
        const result = await this._config_controller.set_config(machine_id, config);
        return res.json(result);
    }
    init() {
        this._router.post("/machine", this.add_machine.bind(this));
        this._router.put("/machine/:machine_id", this.set_config.bind(this));
    }
}
exports.ConfigRouter = ConfigRouter;
exports.config_router = new ConfigRouter();
exports.config_router.init();
