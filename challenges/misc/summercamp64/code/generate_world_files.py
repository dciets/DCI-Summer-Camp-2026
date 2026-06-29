import json
import sys
import struct
import os

MAGIC = b"SCWL"


def main(world_dir, output_dir):
    os.makedirs(output_dir, exist_ok=True)
    for filename in os.listdir(world_dir):
        if filename.endswith(".json"):
            world_name = filename[:-5]
            generate_world_file(world_dir, world_name, output_dir)


def type_to_int(type_str):
    if type_str == "GROUND":
        return 0
    if type_str == "PLATFORM":
        return 1
    if type_str == "HAZARD":
        return 2
    if type_str == "VICTORY_FLAG":
        return 3
    if type_str == "NANOBOT":
        return 4
    if type_str == "FACTORY":
        return 5
    if type_str == "INTERACTIVE":
        return 6
    if type_str == "DECORATION":
        return 7
    return -1


global current_object_id
current_object_id = 0


def get_platform_size(world_objects, platform_id):
    size = 0
    for obj in world_objects:
        if (
            obj["type"] == "PLATFORM"
            and obj["properties"]["platform_id"] == platform_id
        ):
            size += obj["quantity"] if "quantity" in obj else 1
    return size


def next_id():
    global current_object_id
    current_object_id += 1
    return current_object_id


def generate_world_file(world_dir, world_name, output_dir):
    with open(os.path.join(world_dir, f"{world_name}.json"), "r") as f:
        world_data = json.load(f)

    player_position_x, player_position_y = world_data["header"]["player_position"]
    player2_position_x, player2_position_y = world_data["header"].get(
        "player2_position", (0, 0)
    )
    world_objects = world_data["objects"]

    with open(f"{output_dir}/{world_name}.scworld", "wb") as f:
        f.write(MAGIC)
        f.write(struct.pack(">I", player_position_x))
        f.write(struct.pack(">I", player_position_y))
        f.write(struct.pack(">I", player2_position_x))
        f.write(struct.pack(">I", player2_position_y))
        f.write((world_data["header"]["bg"].encode()).ljust(32, b"\0"))
        num_objects = sum(obj.get("quantity", 1) for obj in world_objects)
        f.write(struct.pack(">I", num_objects))

        for obj in world_objects:
            quantity = obj.get("quantity", 1)
            for i in range(quantity):
                x = obj["x"] + (i * obj["width"])
                print(
                    f"Writing object {obj['sprite']} at ({x}, {obj['y']}) with size ({obj['width']}x{obj['height']})"
                )
                f.write(struct.pack(">I", next_id()))
                f.write(struct.pack(">I", x))
                f.write(struct.pack(">I", obj["y"]))
                f.write(struct.pack(">I", obj["width"]))
                f.write(struct.pack(">I", obj["height"]))
                type_int = type_to_int(obj["type"])
                if type_int == -1:
                    print(f"Unknown object type: {obj['type']}")
                    exit(1)
                f.write((obj["sprite"].encode()).ljust(32, b"\0"))
                f.write(struct.pack(">I", type_int))
                set_properties(f, obj, world_objects)


def set_properties(file, obj, world_objects):
    if obj["type"] == "PLATFORM":
        props = obj["properties"]
        platform_id = props["platform_id"]
        is_moving = props.get("is_moving", False)
        move_range = props.get("move_range", 0)
        move_speed = props.get("move_speed", 0)
        file.write(struct.pack(">I", platform_id))
        file.write(struct.pack(">I", get_platform_size(world_objects, platform_id)))
        file.write(struct.pack(">I", int(is_moving)))
        file.write(struct.pack(">I", move_range))
        file.write(struct.pack(">I", move_speed))
    if obj["type"] == "NANOBOT":
        props = obj["properties"]
        move_speed = props.get("move_speed", 1)
        lives = props.get("lives", 1)
        file.write(struct.pack(">I", move_speed))
        file.write(struct.pack(">I", lives))
    if obj["type"] == "FACTORY":
        props = obj.get("properties", {})
        min_ticks_between_spawns = props.get("min_ticks_between_spawns", 3)
        max_ticks_between_spawns = props.get("max_ticks_between_spawns", 10)
        min_ticks_between_waves = props.get("min_ticks_between_waves", 180)
        max_ticks_between_waves = props.get("max_ticks_between_waves", 240)
        min_amount_of_nanobots_per_wave = props.get(
            "min_amount_of_nanobots_per_wave", 1
        )
        max_amount_of_nanobots_per_wave = props.get(
            "max_amount_of_nanobots_per_wave", 5
        )
        min_nanobot_life = props.get("min_nanobot_life", 1)
        max_nanobot_life = props.get("max_nanobot_life", 3)
        min_nanobot_move_speed = props.get("min_nanobot_move_speed", 3)
        max_nanobot_move_speed = props.get("max_nanobot_move_speed", 6)
        life = props.get("life", 20)
        file.write(struct.pack(">I", max_amount_of_nanobots_per_wave))
        file.write(struct.pack(">I", min_amount_of_nanobots_per_wave))
        file.write(struct.pack(">I", max_ticks_between_spawns))
        file.write(struct.pack(">I", min_ticks_between_spawns))
        file.write(struct.pack(">I", max_ticks_between_waves))
        file.write(struct.pack(">I", min_ticks_between_waves))
        file.write(struct.pack(">I", max_nanobot_life))
        file.write(struct.pack(">I", min_nanobot_life))
        file.write(struct.pack(">I", max_nanobot_move_speed))
        file.write(struct.pack(">I", min_nanobot_move_speed))
        file.write(struct.pack(">I", life))
    if obj["type"] == "INTERACTIVE":
        props = obj.get("properties", {})
        interactive_id = props.get("interactive_id", 0)
        file.write(struct.pack(">I", interactive_id))

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(
            "Usage: python generate_world_files.py <worlds_directory> <output_directory>"
        )
        sys.exit(1)

    world_dir = sys.argv[1]
    output_dir = sys.argv[2]
    main(world_dir, output_dir)
