import { Receipt } from '../models/index.js';

function receiptPayload(receipt) {
  const snapshot = receipt.snapshot;
  return {
    type: 'receipt',
    version: 1,
    id: receipt.id,
    code: receipt.code,
    createdAt: snapshot.createdAt,
    restaurant: snapshot.restaurant,
    table: snapshot.table,
    customer: snapshot.customer,
    items: snapshot.items,
    total: Number(snapshot.total)
  };
}

export async function getNextDeviceReceipt(req, res) {
  try {
    const receipt = await Receipt.findOne({
      where: { devicePending: true },
      order: [['createdAt', 'ASC'], ['id', 'ASC']]
    });

    if (!receipt) return res.status(204).end();
    return res.json(receiptPayload(receipt));
  } catch (error) {
    console.error(error);
    return res.status(500).json({ message: 'Não foi possível buscar comprovantes.' });
  }
}

export async function acknowledgeDeviceReceipt(req, res) {
  try {
    const receipt = await Receipt.findByPk(req.params.id);
    if (!receipt) return res.status(404).json({ message: 'Comprovante não encontrado.' });
    if (!receipt.devicePending) return res.status(409).json({ message: 'Comprovante já recebido pelo dispositivo.' });

    await receipt.update({ devicePending: false });
    return res.json({ acknowledged: true, id: receipt.id });
  } catch (error) {
    console.error(error);
    return res.status(500).json({ message: 'Não foi possível confirmar o recebimento.' });
  }
}
