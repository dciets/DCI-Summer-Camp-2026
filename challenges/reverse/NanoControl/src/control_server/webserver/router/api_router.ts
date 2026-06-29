import { Router, Request, Response, NextFunction } from "express";
import {
  AuthController,
  auth_controller,
} from "../controllers/auth_controller";

export class ApiRouter {
  private _router: Router;
  private _auth_controller: AuthController;

  get auth_controller() {
    return this._auth_controller;
  }

  get router() {
    return this._router;
  }

  constructor() {
    this._auth_controller = auth_controller;
    this._router = Router();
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
  public async sign_in(req: Request, res: Response, next: NextFunction) {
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
    } catch (error) {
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
	public async health_check(req: Request, res: Response, next: NextFunction) {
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

export const api_router = new ApiRouter();
api_router.init();
