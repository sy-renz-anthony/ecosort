import express from 'express';
import { retrieveEventRecord } from '../controllers/eventRecord.controller.js';
import userAuthentication from '../functions/userAuthentication.js';
import { binFullError, binEmptiedEvent} from '../controllers/usageRecord.controller.js'

const router =express.Router();

router.post("/search-record", userAuthentication, retrieveEventRecord);
router.post("/bin-full", binFullError);
router.post("/bin-emptied", binEmptiedEvent);

export default router;