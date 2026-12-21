const SRGB_LINEAR_SLOPE = 12.92;
const SRGB_GAMMA = 2.4;
const SRGB_OFFSET = 0.055;
const SRGB_ENCODE_THRESHOLD = 0.0031308;
const SRGB_DECODE_THRESHOLD = SRGB_ENCODE_THRESHOLD * SRGB_LINEAR_SLOPE;

export function srgbEncode(channel: number): number {
  const magnitude = Math.abs(channel);
  if (magnitude <= SRGB_ENCODE_THRESHOLD) return SRGB_LINEAR_SLOPE * channel;

  return Math.sign(channel) * ((1 + SRGB_OFFSET) * magnitude ** (1 / SRGB_GAMMA) - SRGB_OFFSET);
}

export function srgbDecode(channel: number): number {
  const magnitude = Math.abs(channel);
  if (magnitude <= SRGB_DECODE_THRESHOLD) return channel / SRGB_LINEAR_SLOPE;

  return Math.sign(channel) * ((magnitude + SRGB_OFFSET) / (1 + SRGB_OFFSET)) ** SRGB_GAMMA;
}

const A98_RGB_GAMMA = 563 / 256;

const PROPHOTO_LINEAR_SLOPE = 16;
const PROPHOTO_GAMMA = 1.8;
const PROPHOTO_DECODE_THRESHOLD = 16 / 512;

const REC2020_ALPHA = 1.09929682680944;
const REC2020_BETA = 0.018053968510807;
const REC2020_LINEAR_SLOPE = 4.5;
const REC2020_GAMMA = 1 / 0.45;

export function a98Decode(channel: number): number {
  return Math.sign(channel) * Math.abs(channel) ** A98_RGB_GAMMA;
}

export function prophotoDecode(channel: number): number {
  const magnitude = Math.abs(channel);
  if (magnitude <= PROPHOTO_DECODE_THRESHOLD) return channel / PROPHOTO_LINEAR_SLOPE;

  return Math.sign(channel) * magnitude ** PROPHOTO_GAMMA;
}

export function rec2020Decode(channel: number): number {
  const magnitude = Math.abs(channel);
  if (magnitude <= REC2020_BETA * REC2020_LINEAR_SLOPE) return channel / REC2020_LINEAR_SLOPE;

  return Math.sign(channel) * ((magnitude + REC2020_ALPHA - 1) / REC2020_ALPHA) ** REC2020_GAMMA;
}
