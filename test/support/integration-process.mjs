import * as child from 'node:child_process';
import { promisify } from 'node:util';
import './integration-desktop.mjs';

// Keep console helpers invisible. The native observers create the real test
// consoles on their own desktops, with the requested display semantics.
const invisible = { windowsHide: true };
export const capturedTool = { stdio: [0, 'pipe', 'pipe'], ...invisible };
const hidden = start => (file, args, options) => start(file, args, { ...options, ...invisible });
export const execFile = hidden(promisify(child.execFile));
export const spawn = hidden(child.spawn);
export const spawnSync = hidden(child.spawnSync);
export const execFileSync = hidden(child.execFileSync);

// A private screen isolates one observer. A nested job also ends its clients
// when the observer exits. Natural-retirement checks deliberately omit it.
export const privateDesktop = Object.freeze({ MVDM_OBSERVER_PRIVATE_DESKTOP: '1' });
export const observerJob = Object.freeze({ MVDM_OBSERVER_OWN_JOB: '1' });
export const ownedDesktop = Object.freeze({ ...privateDesktop, ...observerJob });
export const hiddenStartup = Object.freeze({ MVDM_OBSERVER_STARTUP_SHOW: 'hidden' });
