import ort from 'onnxruntime-node';
import sharp from 'sharp';
import path from 'path';
import { fileURLToPath } from 'url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);

const CLASS_NAMES = ['bio', 'ewaste', 'nonbio'];
const MODEL_SIZE = 512;

let session = null;

export async function initModel() {
  if (!session) {
    const modelPath = path.join(__dirname, 'ecosort_model.onnx');
    session = await ort.InferenceSession.create(modelPath);
  }
  return session;
}

function iou(boxA, boxB) {
  const x1 = Math.max(boxA.x1, boxB.x1);
  const y1 = Math.max(boxA.y1, boxB.y1);
  const x2 = Math.min(boxA.x2, boxB.x2);
  const y2 = Math.min(boxA.y2, boxB.y2);
  const inter = Math.max(0, x2 - x1) * Math.max(0, y2 - y1);
  const areaA = (boxA.x2 - boxA.x1) * (boxA.y2 - boxA.y1);
  const areaB = (boxB.x2 - boxB.x1) * (boxB.y2 - boxB.y1);
  return inter / (areaA + areaB - inter + 1e-6);
}

function nms(boxes, iouThreshold = 0.45) {
  boxes.sort((a, b) => b.confidence - a.confidence);
  const kept = [];
  while (boxes.length > 0) {
    const current = boxes.shift();
    kept.push(current);
    boxes = boxes.filter((box) => iou(current, box) < iouThreshold);
  }
  return kept;
}

export async function detectWaste(imageBuffer, confThreshold = 0.35) {
  const model = await initModel();

  // Resize image to 512x512 raw RGB pixels
  const { data } = await sharp(imageBuffer)
    .resize(MODEL_SIZE, MODEL_SIZE, { fit: 'fill' })
    .removeAlpha()
    .raw()
    .toBuffer({ resolveWithObject: true });

  // Convert HWC uint8 [0..255] -> CHW float32 [0..1]
  const pixelCount = MODEL_SIZE * MODEL_SIZE;
  const floatData = new Float32Array(3 * pixelCount);
  for (let i = 0; i < pixelCount; i++) {
    floatData[i] = data[i * 3] / 255.0; // R
    floatData[pixelCount + i] = data[i * 3 + 1] / 255.0; // G
    floatData[2 * pixelCount + i] = data[i * 3 + 2] / 255.0; // B
  }

  const inputTensor = new ort.Tensor('float32', floatData, [1, 3, MODEL_SIZE, MODEL_SIZE]);
  const outputs = await model.run({ [model.inputNames[0]]: inputTensor });
  const output = outputs[model.outputNames[0]];

  // YOLOv8 output shape: [1, 4 + numClasses, numAnchors] -> [1, 7, 5376]
  const raw = output.data;
  const numChannels = output.dims[1]; // 4 box coords + 3 classes = 7
  const numAnchors = output.dims[2];

  const candidates = [];
  for (let i = 0; i < numAnchors; i++) {
    let bestScore = 0;
    let bestClassId = -1;

    for (let c = 0; c < CLASS_NAMES.length; c++) {
      const score = raw[(4 + c) * numAnchors + i];
      if (score > bestScore) {
        bestScore = score;
        bestClassId = c;
      }
    }

    if (bestScore >= confThreshold) {
      const cx = raw[0 * numAnchors + i];
      const cy = raw[1 * numAnchors + i];
      const w = raw[2 * numAnchors + i];
      const h = raw[3 * numAnchors + i];

      candidates.push({
        label: CLASS_NAMES[bestClassId],
        confidence: Number(bestScore.toFixed(4)),
        x1: cx - w / 2,
        y1: cy - h / 2,
        x2: cx + w / 2,
        y2: cy + h / 2,
      });
    }
  }

  const detections = nms(candidates).map(({ label, confidence, x1, y1, x2, y2 }) => ({
    label,
    confidence,
    box: [Math.round(x1), Math.round(y1), Math.round(x2), Math.round(y2)],
  }));

  // Determine overall bin status (empty if no detections)
  
  const hasDetection = detections.length > 0;
  const topCategory = hasDetection ? detections[0].label : 'empty';
  const categoryIdx = hasDetection ? CLASS_NAMES.indexOf(topCategory) : -1;

  return {
    success: true,
    status: detections.length > 0 ? 'detected' : 'empty',
    category: topCategory,
    idx: categoryIdx  
};
}