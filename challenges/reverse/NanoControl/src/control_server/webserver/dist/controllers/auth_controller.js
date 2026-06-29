"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
exports.auth_controller = exports.AuthController = void 0;
const EXPECTED_TOKEN = process.env.SUPERUSER_TOKEN;
class AuthController {
    constructor() { }
    sign_in(token) {
        if (!token) {
            return {
                success: false,
                error: "Missing token",
            };
        }
        if (token === EXPECTED_TOKEN) {
            return {
                success: true,
                data: token,
            };
        }
        return {
            success: false,
            error: "Invalid token",
        };
    }
}
exports.AuthController = AuthController;
exports.auth_controller = new AuthController();
