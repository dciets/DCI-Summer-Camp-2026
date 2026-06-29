import { Router, Request, Response, NextFunction } from "express";
import {
  logs_controller,
  LogsController,
} from "../controllers/logs_controller";
import { LogSource } from "../types/log_source";

export class LogsRouter {
  private _router: Router;
  private _logs_controller: LogsController;

  get logs_controller() {
    return this._logs_controller;
  }

  get router() {
    return this._router;
  }
  constructor() {
    this._logs_controller = logs_controller;
    this._router = Router();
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
  public async logs(req: Request<{ source: string }>, res: Response, next: NextFunction) {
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
	public async get_log_sources(req: Request, res: Response, next: NextFunction) {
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
	public async add_source(req: Request, res: Response, next: NextFunction) {
		const log_source: LogSource = req.body;
		const result = await this._logs_controller.add_source(log_source);
    return res.json(result);
  }

  init() {
    this._router.get("/sources", this.get_log_sources.bind(this));
    this._router.get("/:source", this.logs.bind(this));
    this._router.post("/sources", this.add_source.bind(this));
  }
}

export const logs_router = new LogsRouter();
logs_router.init();
