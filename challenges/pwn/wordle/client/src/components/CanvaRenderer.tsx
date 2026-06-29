import { Canvas, FillType, Path, Skia } from "@shopify/react-native-skia";

type CanvasOp =
  | ["beginPath"]
  | ["closePath"]
  | ["moveTo", number, number]
  | ["lineTo", number, number]
  | ["bezierCurveTo", number, number, number, number, number, number]
  | ["quadraticCurveTo", number, number, number, number]
  | ["fill"]
  | ["fill", "evenodd"]
  | ["stroke"];

interface CanvaData {
  width: number;
  height: number;
  ops: CanvasOp[];
}

interface CanvaRendererProps {
  data: CanvaData;
  scale?: number;
  color?: string;
}

export function CanvaRenderer({
  data,
  scale = 1,
  color = "#ffffff",
}: CanvaRendererProps) {
  const paths = buildPaths(data.ops);

  return (
    <Canvas
      style={{
        width: data.width * scale,
        height: data.height * scale,
      }}
    >
      {paths.map((pathData, index) => (
        <Path
          key={index}
          path={pathData.path}
          color={color}
          style={pathData.style}
          transform={[{ scale }]}
        />
      ))}
    </Canvas>
  );
}

interface PathData {
  path: ReturnType<typeof Skia.Path.Make>;
  style: "fill" | "stroke";
}

function buildPaths(ops: CanvasOp[]): PathData[] {
  const paths: PathData[] = [];
  let currentPath = Skia.Path.Make();

  for (const op of ops) {
    const command = op[0];

    switch (command) {
      case "beginPath":
        currentPath = Skia.Path.Make();
        break;

      case "closePath":
        currentPath.close();
        break;

      case "moveTo":
        currentPath.moveTo(op[1], op[2]);
        break;

      case "lineTo":
        currentPath.lineTo(op[1], op[2]);
        break;

      case "bezierCurveTo":
        currentPath.cubicTo(op[1], op[2], op[3], op[4], op[5], op[6]);
        break;

      case "quadraticCurveTo":
        currentPath.quadTo(op[1], op[2], op[3], op[4]);
        break;

      case "fill":
        currentPath.close();
        if (op[1] === "evenodd") {
          currentPath.setFillType(FillType.EvenOdd);
        }
        paths.push({ path: currentPath, style: "fill" });
        currentPath = Skia.Path.Make();
        break;

      case "stroke":
        paths.push({ path: currentPath, style: "stroke" });
        currentPath = Skia.Path.Make();
        break;
    }
  }

  return paths;
}

export type { CanvaData, CanvasOp };
