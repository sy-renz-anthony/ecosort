import express from 'express';
import {recordUsageEvent, retrieveUsageRecord, retrieveChartValuesThisWeek, retrieveAllUsageRecord} from '../controllers/usageRecord.controller.js';
import userAuthentication from '../functions/userAuthentication.js';

const router =express.Router();

router.post("/usage-event-occured", recordUsageEvent);
router.post("/search-record", userAuthentication, retrieveUsageRecord);
router.get("/chart-values", userAuthentication, retrieveChartValuesThisWeek);
router.get("/all-usage", userAuthentication, retrieveAllUsageRecord);

export default router;