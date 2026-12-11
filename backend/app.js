import express from 'express';
import { config as dotenvConfig } from 'dotenv';
import fs from 'fs';
import cors from 'cors';
import cookieParser from "cookie-parser";

import { dbConnectionString } from './config/db.js';
import deviceRouters from './routers/devices.router.js';
import userRouters from './routers/user.router.js';
import usageRouters from './routers/usageRecord.router.js';
import eventRouters from './routers/eventRecord.router.js';
import volumeRecordRouters from './routers/volumeRecord.router.js';

import checkOfflineDevices from './functions/checkOfflineDevices.js';
import checkDevicesForFullBin from './functions/checkDevicesForFullBin.js';

import multer from 'multer';
import { initModel, detectWaste } from './AI/detector.js';

const secretPath =
  fs.existsSync('/etc/secrets/.env')
    ? '/etc/secrets/.env' // Render.com
    : './etc/secrets/.env'; // Local

dotenvConfig({ path: secretPath });

const app=express();

const PORT = process.env.PORT || 5000;

await initModel();
const upload = multer({ storage: multer.memoryStorage() });

app.use(cookieParser());
app.use(express.json());

//----------------------------------------------------
app.use(cors({
  origin: (origin, callback) => {
    if (!origin || origin === "null")
      return callback(null, false);

    return callback(null, origin);
  },
  credentials: true
}));
/*
  app.use(cors({
  origin: (origin, callback) => {
    if (!origin || origin === "null") return callback(null, true);
    return callback(null, origin);
  },
  credentials: true
}));
*/
//-----------------------------------------------------------------

app.use("/api/devices", deviceRouters);
app.use("/api/users", userRouters);
app.use("/api/usages", usageRouters);
app.use("/api/events", eventRouters);
app.use("/api/volume-records", volumeRecordRouters);

app.post('/api/detect-waste', upload.single('file'), async (req, res) => {
  try {
    if (!req.file) {
      return res.status(400).json({ error: 'No image uploaded under field "image"' });
    }

    const result = await detectWaste(req.file.buffer);
    console.log(JSON.stringify(result));

    return res.json(result);
  } catch (err) {
    console.error('ONNX inference error:', err);
    return res.status(500).json({ error: 'Failed to run waste detection' });
  }
});

setInterval(checkOfflineDevices, 60000);
//setInterval(checkDevicesForFullBin, 4800000);

app.listen(PORT, ()=>{
    dbConnectionString();
    console.log("server started at http://localhost:"+PORT);
    //checkDevicesForFullBin();
});