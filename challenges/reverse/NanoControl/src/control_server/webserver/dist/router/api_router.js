"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
exports.api_router = exports.ApiRouter = void 0;
const express_1 = require("express");
const auth_controller_1 = require("../controllers/auth_controller");
class ApiRouter {
    _router;
    _auth_controller;
    get auth_controller() {
        return this._auth_controller;
    }
    get router() {
        return this._router;
    }
    constructor() {
        this._auth_controller = auth_controller_1.auth_controller;
        this._router = (0, express_1.Router)();
        this.init();
    }
    /**
     * @openapi
     * /api/sign_in:
     *   post:
     *     summary: Sign in with the superuser token
     *     tags:
     *       - Auth
       *     parameters:
       *       - in: header
       *         name: Authorization
       *         required: true
       *         schema:
       *           type: string
       *         description: SUPERUSER TOKEN
       *     responses:
       *       200:
       *         description: Successfully signed in
       *         content:
       *           application/json:
       *             schema:
       *               type: object
       *               properties:
       *                 success:
       *                   type: boolean
       *                 message:
       *                   type: string
       *       400:
       *         description: Missing token
       *         content:
       *           application/json:
       *             schema:
       *               type: object
       *               properties:
       *                 success:
       *                   type: boolean
       *                 error:
       *                   type: string
       *       401:
       *         description: Invalid token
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
    async sign_in(req, res, next) {
        const token = req.headers["authorization"] || "";
        try {
            if (!token) {
                return res.status(400).json({
                    success: false,
                    error: "Missing token",
                });
            }
            const data = this._auth_controller.sign_in(token);
            if (!data.success) {
                return res.status(401).json({
                    success: false,
                    error: data.error || "Invalid token",
                });
            }
            req.session.loggedIn = true;
            return res.json({
                success: true,
                message: "Successfully signed in",
            });
        }
        catch (error) {
            return res.status(401).json({
                success: false,
                error: "Invalid token",
            });
        }
    }
    /**
     * @openapi
     * /api/healthcheck:
     *   get:
     *     summary: Check API health
     *     tags:
     *       - System
     *     responses:
     *       200:
     *         description: API health status
     *         content:
     *           application/json:
     *             schema:
     *               type: object
     *               properties:
     *                 success:
     *                   type: boolean
     *                 message:
     *                   type: string
     */
    async health_check(req, res, next) {
        return res.json({
            success: true,
            message: "API is healthy",
        });
    }
    init() {
        this._router.post("/sign_in", this.sign_in.bind(this));
        this._router.get("/healthcheck", this.health_check.bind(this));
    }
}
exports.ApiRouter = ApiRouter;
exports.api_router = new ApiRouter();
exports.api_router.init();
