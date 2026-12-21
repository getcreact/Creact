import {a98Decode, prophotoDecode, rec2020Decode, srgbDecode, srgbEncode} from "./color-transfer.js";
import type {CrSrgbTriple} from "./types.js";

type CrVec3 = CrSrgbTriple;

type CrMat3 = readonly [CrVec3, CrVec3, CrVec3];

function eachChannel(vector: CrVec3, transform: (channel: number) => number): CrVec3 {
  return [transform(vector[0]), transform(vector[1]), transform(vector[2])];
}

function dotRow(row: CrVec3, vector: CrVec3): number {
  return row[0] * vector[0] + row[1] * vector[1] + row[2] * vector[2];
}

function multiply(matrix: CrMat3, vector: CrVec3): CrVec3 {
  return [dotRow(matrix[0], vector), dotRow(matrix[1], vector), dotRow(matrix[2], vector)];
}

const XYZ_D65_TO_LINEAR_SRGB: CrMat3 = [
  [3.2409699419045213, -1.5373831775700935, -0.4986107602930033],
  [-0.9692436362808798, 1.8759675015077206, 0.04155505740717561],
  [0.05563007969699361, -0.20397695888897657, 1.0569715142428786],
];

const LINEAR_DISPLAY_P3_TO_XYZ_D65: CrMat3 = [
  [0.4865709486482162, 0.26566769316909306, 0.1982172852343625],
  [0.2289745640697488, 0.6917385218365064, 0.079286914093745],
  [0.0, 0.04511338185890264, 1.043944368900976],
];

const LINEAR_A98_RGB_TO_XYZ_D65: CrMat3 = [
  [0.5766690429101305, 0.1855582379065463, 0.1882286462349947],
  [0.29734497525053605, 0.6273635662554661, 0.07529145049861307],
  [0.02703136138641234, 0.07068885253582723, 0.9913375368376388],
];

const LINEAR_PROPHOTO_RGB_TO_XYZ_D50: CrMat3 = [
  [0.7977666449006423, 0.1351812974005331, 0.0313477341283922],
  [0.2880748288194013, 0.7118352342418731, 0.00008993693872564],
  [0.0, 0.0, 0.8251046025104602],
];

const LINEAR_REC2020_TO_XYZ_D65: CrMat3 = [
  [0.6369580483012914, 0.14461690358620832, 0.1688809751641721],
  [0.2627002120112671, 0.6779980715188708, 0.05930171646986196],
  [0.0, 0.028072693049087428, 1.060985057710791],
];

const XYZ_D50_TO_XYZ_D65_BRADFORD: CrMat3 = [
  [0.9554734527042182, -0.023098536874261423, 0.0632593086610217],
  [-0.028369706963208136, 1.0099954580058226, 0.021041398966943008],
  [0.012314001688319899, -0.020507696433477912, 1.3303659366080753],
];

const LINEAR_LMS_TO_XYZ_D65: CrMat3 = [
  [1.2268798758459243, -0.5578149944602171, 0.2813910456659647],
  [-0.0405757452148008, 1.112286803280317, -0.0717110580655164],
  [-0.0763729366746601, -0.4214933324022432, 1.5869240198367816],
];

const OKLAB_TO_NONLINEAR_LMS: CrMat3 = [
  [1.0, 0.3963377773761749, 0.2158037573099136],
  [1.0, -0.1055613458156586, -0.0638541728258133],
  [1.0, -0.0894841775298119, -1.2914855480194092],
];

const D50_WHITE_POINT: CrVec3 = [0.3457 / 0.3585, 1.0, (1.0 - 0.3457 - 0.3585) / 0.3585];

function linearSrgbToSrgb(linear: CrVec3): CrSrgbTriple {
  return eachChannel(linear, srgbEncode);
}

function xyzD65ToSrgb(xyz: CrVec3): CrSrgbTriple {
  return linearSrgbToSrgb(multiply(XYZ_D65_TO_LINEAR_SRGB, xyz));
}

const CIE_KAPPA = 24389 / 27;
const CIE_EPSILON = 216 / 24389;

function labToXyzD50(l: number, a: number, b: number): CrVec3 {
  const fy = (l + 16) / 116;
  const fx = a / 500 + fy;
  const fz = fy - b / 200;
  const x = fx ** 3 > CIE_EPSILON ? fx ** 3 : (116 * fx - 16) / CIE_KAPPA;
  const y = l > CIE_KAPPA * CIE_EPSILON ? fy ** 3 : l / CIE_KAPPA;
  const z = fz ** 3 > CIE_EPSILON ? fz ** 3 : (116 * fz - 16) / CIE_KAPPA;

  return [x * D50_WHITE_POINT[0], y * D50_WHITE_POINT[1], z * D50_WHITE_POINT[2]];
}

function polarToRect(chroma: number, hueDeg: number): [number, number] {
  const radians = (hueDeg * Math.PI) / 180;

  return [chroma * Math.cos(radians), chroma * Math.sin(radians)];
}

export function labToSrgb(l: number, a: number, b: number): CrSrgbTriple {
  return xyzD65ToSrgb(multiply(XYZ_D50_TO_XYZ_D65_BRADFORD, labToXyzD50(l, a, b)));
}

export function lchToSrgb(l: number, chroma: number, hue: number): CrSrgbTriple {
  const [a, b] = polarToRect(chroma, hue);

  return labToSrgb(l, a, b);
}

export function oklabToSrgb(l: number, a: number, b: number): CrSrgbTriple {
  const lms = multiply(OKLAB_TO_NONLINEAR_LMS, [l, a, b]);
  const cubed = eachChannel(lms, (channel) => channel ** 3);

  return xyzD65ToSrgb(multiply(LINEAR_LMS_TO_XYZ_D65, cubed));
}

export function oklchToSrgb(l: number, chroma: number, hue: number): CrSrgbTriple {
  const [a, b] = polarToRect(chroma, hue);

  return oklabToSrgb(l, a, b);
}

export function predefinedRgbToSrgb(space: string, r: number, g: number, b: number): CrSrgbTriple | null {
  if (space === "srgb") return [r, g, b];

  if (space === "srgb-linear") return linearSrgbToSrgb([r, g, b]);

  if (space === "display-p3") {
    const linear = eachChannel([r, g, b], srgbDecode);

    return xyzD65ToSrgb(multiply(LINEAR_DISPLAY_P3_TO_XYZ_D65, linear));
  }

  if (space === "a98-rgb") {
    const linear = eachChannel([r, g, b], a98Decode);

    return xyzD65ToSrgb(multiply(LINEAR_A98_RGB_TO_XYZ_D65, linear));
  }

  if (space === "prophoto-rgb") {
    const linear = eachChannel([r, g, b], prophotoDecode);

    return xyzD65ToSrgb(multiply(XYZ_D50_TO_XYZ_D65_BRADFORD, multiply(LINEAR_PROPHOTO_RGB_TO_XYZ_D50, linear)));
  }

  if (space === "rec2020") {
    const linear = eachChannel([r, g, b], rec2020Decode);

    return xyzD65ToSrgb(multiply(LINEAR_REC2020_TO_XYZ_D65, linear));
  }

  return null;
}

export function xyzToSrgb(space: string, x: number, y: number, z: number): CrSrgbTriple | null {
  if (space === "xyz" || space === "xyz-d65") return xyzD65ToSrgb([x, y, z]);

  if (space === "xyz-d50") {
    return xyzD65ToSrgb(multiply(XYZ_D50_TO_XYZ_D65_BRADFORD, [x, y, z]));
  }

  return null;
}
