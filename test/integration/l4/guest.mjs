import assert from 'node:assert/strict';
import { addonPath } from '../../support/release-path.mjs';
import { fixtureOptions, withEvidence } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop } from '../observation/runtime-package.mjs';
import { setupSession } from '../boot-media/setup-session.mjs';
import { observeWin3 } from './observer.mjs';
import { install } from './setup.mjs';

const args=fixtureOptions(['Observer','PackageRoot','BootRoot','Version','RunRoot','DosRoot','DriveRoot']);
const {Observer,Version:version,DosRoot:dos,DriveRoot:c}=args;
assert(['30','31','32'].includes(version));
const addon=leaf=>addonPath(args.BootRoot,leaf);

function boot(action) {
    return setupSession(args,420000,0,async context=>{
        await context.trace();
        await observeWin3({...context,action,setup:version});
        await context.trace('Win'+version+'-setup-finish');
    });
}

requirePrivateDesktop(Observer);
await withEvidence('win3-session',args.RunRoot,logs=>install({c,logs,boot,addon,version,dos}));
