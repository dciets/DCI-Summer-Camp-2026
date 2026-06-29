import { Response } from "../types/response";
import { promisify } from "util";
import { execFile } from "child_process";
import { unflatten } from "flat";
const execPromise = promisify(execFile);

const RESPONSE_EXPEXTED_FLAG = 1;
const POSITIVE_RESPONSE_EXPECTED_FLAG = 2;
const INTERNAL_FUNCTION_FLAG = 4;
const EXECUTION_MODE_FLAG = 8;
const SANDBOXED_FLAG = 16;
const UNUSED_FLAG = 32;
const RUN_SYNCHRONOUSLY_FLAG = 64;
const RUN_ON_CONTROLER_MACHINE_FLAG = 128;

export class ConfigController {
  async_script_execution_queue: any[];
  machine_configs: { [key: string]: any };

  constructor() {
    this.async_script_execution_queue = [];
    this.machine_configs = {
      dev_cred_access_control_server: {
        machine_id: "dev_cred_access_control_server",
        display_name: "Development Credential Access Control Server",
        role: "public ingress",
        status: "online",
        network_segments: ["public", "net_m2_m3"],
        service: {
          protocol: "http",
          listen_port: 8080,
          exposed: true,
        },
        resources: {
          base_load_percent: 18,
          cpu_limit_percent: 35,
          memory_limit_mb: 512,
        },
        peers: ["cred_access_control_client"],
        logging: {
          sources: ["network", "infra"],
          level: "info",
        },
      },
      cred_access_control_client: {
        machine_id: "cred_access_control_client",
        display_name: "Credential Access Control Client",
        role: "network bridge client",
        status: "online",
        network_segments: ["net_m2_m3"],
        service: {
          protocol: "tcp",
          exposed: false,
        },
        resources: {
          base_load_percent: 34,
          cpu_limit_percent: 45,
          memory_limit_mb: 768,
        },
        peers: [
          "dev_cred_access_control_server",
          "private_cred_access_control_server",
        ],
        logging: {
          sources: ["network"],
          level: "info",
        },
      },
      private_cred_access_control_server: {
        machine_id: "private_cred_access_control_server",
        display_name: "Private Credential Access Control Server",
        role: "internal auth relay",
        status: "online",
        network_segments: ["net_m2_m3", "private_auth"],
        service: {
          protocol: "http",
          exposed: false,
        },
        resources: {
          base_load_percent: 42,
          cpu_limit_percent: 50,
          memory_limit_mb: 1024,
        },
        peers: ["cred_access_control_client"],
        logging: {
          sources: ["network", "infra"],
          level: "info",
        },
      },
      nanocontrol_client: {
        machine_id: "nanocontrol_client",
        display_name: "NanoControl Client",
        role: "operator terminal",
        status: "online",
        network_segments: ["operator", "nanocontrol"],
        service: {
          protocol: "http",
          exposed: false,
        },
        resources: {
          base_load_percent: 26,
          cpu_limit_percent: 40,
          memory_limit_mb: 512,
        },
        peers: ["nanocontrol_server"],
        logging: {
          sources: ["infra"],
          level: "info",
        },
      },
      nanocontrol_server: {
        machine_id: "nanocontrol_server",
        display_name: "NanoControl Server",
        role: "db linked service",
        status: "warn",
        network_segments: ["nanocontrol", "control", "database"],
        machine_group: "nanocontrol_data_plane",
        service: {
          protocol: "http",
          exposed: false,
        },
        resources: {
          base_load_percent: 67,
          cpu_limit_percent: 80,
          memory_limit_mb: 2048,
        },
        peers: ["nanocontrol_client", "control_server", "db_server"],
        logging: {
          sources: ["network", "infra"],
          level: "warn",
        },
      },
      control_server: {
        machine_id: "control_server",
        display_name: "Control Server",
        role: "infrastructure control",
        status: "isolated",
        network_segments: ["control"],
        service: {
          protocol: "http",
          listen_port: 8080,
          exposed: false,
        },
        resources: {
          base_load_percent: 53,
          cpu_limit_percent: 70,
          memory_limit_mb: 1536,
        },
        peers: ["nanocontrol_server"],
        logging: {
          sources: ["infra"],
          level: "error",
        },
      },
    };
  }

  public add_machine(machine_config: any): Response<string> {
    console.log;
    if (!machine_config) {
      return {
        success: false,
        error: "Missing machine_config",
      };
    }

    let config: any = unflatten(machine_config);
    if (!config.machine_id) {
      return {
        success: false,
        error: "Missing machine_id in machine_config",
      };
    }
    if (this.machine_configs[config.machine_id]) {
      return {
        success: false,
        error: "Machine with this machine_id already exists",
      };
    }
    if (!config.display_name) {
      return {
        success: false,
        error: "Missing display_name in machine_config",
      };
    }
    if (!config.role) {
      return {
        success: false,
        error: "Missing role in machine_config",
      };
    }
    if (!config.status) {
      return {
        success: false,
        error: "Missing status in machine_config",
      };
    }
    if (!config.network_segments) {
      return {
        success: false,
        error: "Missing network_segments in machine_config",
      };
    }
    if (!config.service) {
      return {
        success: false,
        error: "Missing service in machine_config",
      };
    }
    if (!config.resources) {
      return {
        success: false,
        error: "Missing resources in machine_config",
      };
    }
    if (!config.peers) {
      return {
        success: false,
        error: "Missing peers in machine_config",
      };
    }
    if (!config.logging) {
      return {
        success: false,
        error: "Missing logging in machine_config",
      };
    }
    if (!config.logging.sources) {
      return {
        success: false,
        error: "Missing logging.sources in machine_config",
      };
    }
    if (!config.logging.level) {
      return {
        success: false,
        error: "Missing logging.level in machine_config",
      };
    }
    config.run_pre_execution_script = false;
    config.pre_execution_script = undefined;
    this.machine_configs[config.machine_id] = config;
    return {
      success: true,
      data: "Machine added successfully",
    };
  }
  
  public async set_config(
    machine_id: string,
    config: any,
  ): Promise<Response<string>> {
    if (!machine_id) {
      return {
        success: false,
        error: "Missing machine_id",
      };
    }
    if (!config) {
      return {
        success: false,
        error: "Missing config",
      };
    }

    if (!this.machine_configs.hasOwnProperty(machine_id)) {
      return {
        success: false,
        error: "Invalid machine_id",
      };
    }
    console.log(
      "Run pre execution script flag:",
      config.run_pre_execution_script,
    );
    console.log("Run pre execution script:", config.pre_execution_script);
    let script_execution_output = "";
    if (
      config["run_pre_execution_script"] &&
      config["run_pre_execution_script"] === true
    ) {
      const result = await this.run_pre_execution_script(config);
      if (!result.success) {
        return {
          success: false,
          error: `Pre-execution script failed: ${result.error}`,
        };
      }

      if (result.data) {
        script_execution_output = result.data;
      }
    }
    this.set_config_for_machine(machine_id, config);

    return {
      success: true,
      data: script_execution_output || "Config set successfully",
    };
  }

  private set_config_for_machine(machine_id: string, config: any): void {
    this.machine_configs[machine_id] = config;
  }

  private async run_pre_execution_script(
    config: any,
  ): Promise<Response<string>> {
    let pre_exec_script = config["pre_execution_script"];
    if (!pre_exec_script) {
      return {
        success: false,
        error: "Missing pre_execution_script in config",
      };
    }
    if (!pre_exec_script["flags"]) {
      return {
        success: false,
        error: "Missing flags in pre_execution_script",
      };
    }
    if (
      !this.get_flag_value(
        pre_exec_script["flags"],
        RUN_ON_CONTROLER_MACHINE_FLAG,
      )
    ) {
      return {
        success: true,
        data: "Pre-execution script is set to run on target machine, skipping execution on controller",
      };
    }
    if (!pre_exec_script["type"]) {
      pre_exec_script["type"] = "js";
    }

    if (this.get_flag_value(pre_exec_script["flags"], INTERNAL_FUNCTION_FLAG)) {
      return this.execute_internal_function(pre_exec_script);
    } else {
      return await this.execute_external_script(pre_exec_script);
    }
  }

  private get_flag_value(flags: number, flag: number): boolean {
    return (flags & flag) === flag;
  }

  private execute_internal_function(script: any): Response<string> {
    const function_name = script["function_name"];
    if (!this.validate_internal_function(function_name)) {
      return {
        success: false,
        error: "Invalid internal function name",
      };
    }

    const result = this.get_function_by_name(function_name)();

    return this.get_script_execution_response(result, script["flags"]);
  }

  private get_script_execution_response(
    result: any,
    flags: number,
  ): Response<string> {
    if (!this.get_flag_value(flags, RESPONSE_EXPEXTED_FLAG)) {
      return {
        success: true,
        data: "Internal function executed successfully, no response expected",
      };
    }
    if (
      this.get_flag_value(flags, POSITIVE_RESPONSE_EXPECTED_FLAG) &&
      !result
    ) {
      return {
        success: false,
        error: "Internal function executed but returned a negative response",
      };
    }
    return {
      success: true,
      data: "Internal function executed successfully with expected response",
    };
  }

  private validate_internal_function(function_name: string): boolean {
    const allowed_functions = ["ping", "check_disk_space"];
    return allowed_functions.includes(function_name);
  }

  private get_function_by_name(function_name: string): Function {
    const functions: { [key: string]: Function } = {
      ping: () => {
        console.log("Pinging system...");
        return true;
      },
      check_disk_space: () => {
        console.log("Checking disk space...");
        return false;
      },
    };
    return functions[function_name];
  }

  private async execute_external_script(
    script: any,
  ): Promise<Response<string>> {
    const script_content = script["script"];
    if (!script_content) {
      return {
        success: false,
        error: "Missing script in pre_execution_script",
      };
    }

    if (this.get_flag_value(script["flags"], EXECUTION_MODE_FLAG)) {
      return this.execute_script_from_path(script);
    }
    return await this.execute_script_from_content(script);
  }

  private execute_script_from_path(script: any): Response<string> {
    return {
      success: false,
      data: "External script functionality is not implemented yet (script path execution)",
    };
  }

  private async execute_script_from_content(
    script: any,
  ): Promise<Response<string>> {
    if (script["type"] !== "standalone bash") {
      return {
        success: false,
        error: "Unsupported script type for content execution",
      };
    }

    if (!this.get_flag_value(script["flags"], RUN_SYNCHRONOUSLY_FLAG)) {
      this.async_script_execution_queue.push(script);
      return {
        success: true,
        data: "Script added to asynchronous execution queue",
      };
    }
    const SANDBOXED = this.get_flag_value(script["flags"], SANDBOXED_FLAG);
    if (!SANDBOXED) {
      return {
        success: false,
        error: "Only sandboxed script execution is allowed for content scripts",
      };
    }
    let sandbox_dir =
      "/app/command_execution/sandbox/" +
      Math.random().toString(36).substring(2);

    try {
      await execPromise("/bin/mkdir", ["-p", sandbox_dir], {
        cwd: "/app",
      });
    } catch (error) {
      console.error(`Failed to create sandbox directory: ${error}`);
      return {
        success: false,
        error: "Failed to create sandbox directory",
      };
    }
    try {
      await execPromise("/bin/chmod", ["700", sandbox_dir], {
        cwd: "/app",
      });
    } catch (error) {
      console.error(
        `Failed to set permissions for sandbox directory: ${error}`,
      );
      return {
        success: false,
        error: "Failed to set permissions for sandbox directory",
      };
    }
    let stdout, stderr;
    try {
      ({ stdout, stderr } = await execPromise(
        "/bin/bash",
        ["-r", "-c", script["script"]],
        { cwd: sandbox_dir },
      ));
      if (stderr) {
        console.error(`Script execution stderr: ${stderr}`);
        return {
          success: false,
          error: "Script execution failed",
        };
      }
    } catch (error) {
      console.error(`Script execution error: ${error}`);
      return {
        success: false,
        error: "Script execution failed",
      };
    }
    return {
      success: true,
      data: stdout,
    };
  }
}
export const config_controller = new ConfigController();
