import { LogSource } from "../types/log_source";
import { Response } from "../types/response";
import { readdir, readFile, stat } from "fs/promises";
import { resolve } from "path";
import { SERVER_ROOT } from "../index";
export class LogsController {
  log_sources: string[] = ["network", "infra"];

  _log_source_metadata: Record<string, LogSource> = {
    network: {
      name: "network",
      description: "Logs related to network activity",
      directory_path: "/app/appdata/logs/network",
      file_extension: ".log",
    },
    infra: {
      name: "infra",
      description: "Logs related to infrastructure status",
      directory_path: "/app/appdata/logs/infra",
      file_extension: ".log",
    },
  };
  constructor() {}

  public get_log_sources(): Response<string[]> {
    return {
      success: true,
      data: this.log_sources,
    };
  }

  public async logs(source: string): Promise<Response<string[]>> {
    if (!this.log_sources.includes(source)) {
      return {
        success: false,
        error: "Invalid log source",
      };
    }
    let files = await this.read_log_directory(source);
    if (!files.success) {
      return {
        success: false,
        error: files.error,
      };
    }
    let data = files.data || [];
    if (data.length === 0) {
      return {
        success: true,
        data: [],
      };
    }

    let logs = [];
    for (let file of data) {
      let content = await this.read_log_file(source, file);
      if (!content.success) {
        return {
          success: false,
          error: content.error,
        };
      }
      let lines = content.data || [];
      lines = lines.map((line) => `[${source}]/[${file}] ${line}`);

      logs.push(...lines);
    }
    return {
      success: true,
      data: logs,
    };
  }

  private async read_log_directory(
    log_source: string,
  ): Promise<Response<string[]>> {
    if (!this._log_source_metadata[log_source]) {
      return {
        success: false,
        error: "Invalid log source",
      };
    }

    let metadata = this._log_source_metadata[log_source];
    let files;
    try {
      files = await readdir(metadata.directory_path);
    } catch (err) {
      console.error(`Error reading log directory: ${err}`);
      return {
        success: false,
        error: "Failed to read log directory",
      };
    }

    let log_files = files.filter((file) =>
      file.endsWith(metadata.file_extension),
    );

    return {
      success: true,
      data: log_files,
    };
  }

  private async read_log_file(
    log_source: string,
    file_name: string,
  ): Promise<Response<string[]>> {
    if (!this._log_source_metadata[log_source]) {
      return {
        success: false,
        error: "Invalid log source",
      };
    }
    let metadata = this._log_source_metadata[log_source];
    let file_path = `${metadata.directory_path}/${file_name}`;
    let content;
    try {
      content = await readFile(file_path, "utf-8");
    } catch (err) {
      return {
        success: false,
        error: "Failed to read log file",
      };
    }

    return {
      success: true,
      data: content.split("\n").filter((line) => line.trim() !== ""),
    };
  }

  public async add_source(log_source: LogSource): Promise<Response<null>> {
    if (
      !log_source ||
      !log_source.name ||
      !log_source.directory_path ||
      !log_source.file_extension ||
      !log_source.description
    ) {
      return {
        success: false,
        error: "Missing required log source fields",
      };
    }
    if (this.log_sources.includes(log_source.name)) {
      return {
        success: false,
        error: "Log source already exists",
      };
    }
    log_source.name = log_source.name.trim();
    if (log_source.name === "") {
      return {
        success: false,
        error: "Log source name cannot be empty",
      };
    }
    log_source.directory_path = log_source.directory_path.trim();
    if (log_source.directory_path === "") {
      return {
        success: false,
        error: "Log source directory path cannot be empty",
      };
    }
    log_source.file_extension = log_source.file_extension.trim();
    if (log_source.file_extension === "") {
      return {
        success: false,
        error: "Log source file extension cannot be empty",
      };
    }

    log_source.directory_path = resolve(log_source.directory_path);
    console.log(`Resolved log source directory path: ${log_source.directory_path}`);
    if (!log_source.directory_path.startsWith(SERVER_ROOT)) {
      return {
        success: false,
        error: "Log source directory must be within the server directory",
      };
    }

    if (!log_source.file_extension.startsWith(".")) {
      return {
        success: false,
        error: "Log source file extension must start with a dot",
      };
    }
    try {
      const stat_result = await stat(log_source.directory_path);
      if (!stat_result.isDirectory()) {
        return {
          success: false,
          error: "Provided path is not a directory",
        };
      }
    } catch (err) {
      return {
        success: false,
        error: "Directory does not exist",
      };
    }
    this.log_sources.push(log_source.name);
    this._log_source_metadata[log_source.name] = log_source;

    return {
      success: true,
    };
  }
}
export const logs_controller = new LogsController();
