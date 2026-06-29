import { Response } from "../types/response";

const EXPECTED_TOKEN: string = process.env.SUPERUSER_TOKEN!;
export class AuthController {

  constructor() {}

  public sign_in(token: string): Response<string> {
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
export const auth_controller = new AuthController();
