import { timingSafeEqual } from 'node:crypto';

export function authenticateDevice(req, res, next) {
  const expectedKey = process.env.ESP32_API_KEY;
  if (!expectedKey) {
    return res.status(503).json({ message: 'Acesso do dispositivo não configurado.' });
  }

  const suppliedKey = req.get('x-device-key') || '';
  const expected = Buffer.from(expectedKey, 'utf8');
  const supplied = Buffer.from(suppliedKey, 'utf8');
  if (expected.length !== supplied.length || !timingSafeEqual(expected, supplied)) {
    return res.status(401).json({ message: 'Chave do dispositivo inválida.' });
  }

  next();
}
