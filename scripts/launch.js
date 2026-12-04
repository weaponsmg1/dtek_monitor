'use strict';

const { spawn } = require('child_process');
const electronPath = require('electron');

const env = Object.assign({}, process.env);
delete env.ELECTRON_RUN_AS_NODE;

const args = ['.'].concat(process.argv.slice(2));
const child = spawn(electronPath, args, {
  stdio: 'inherit',
  env: env,
  windowsHide: false
});

child.on('close', (code) => {
  process.exit(code || 0);
});
