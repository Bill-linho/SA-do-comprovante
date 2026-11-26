import { Router } from 'express';
import { acknowledgeDeviceReceipt, getNextDeviceReceipt } from '../controllers/deviceController.js';
import { authenticateDevice } from '../middlewares/deviceAuth.js';

const router = Router();
router.use(authenticateDevice);
router.get('/receipts/next', getNextDeviceReceipt);
router.post('/receipts/:id/ack', acknowledgeDeviceReceipt);

export default router;
