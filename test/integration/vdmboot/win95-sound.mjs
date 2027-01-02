import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { matchesSafePowerOff } from '../ntvdm64-386/safe-power-off.mjs';

const blue = 0x0000a8, white = 0xfcfcfc, gray = 0xc0c4c8;

// Use the newly installed desktop. No WIN.INI launch entry or imported hive.
async function run({click, keys, type, until}, command) {
    await click(22,464);
    await until('Start menu',p=>p(24,375)===0x84888c && p(164,367)===gray);
    await keys('r');
    await until('Run',p=>p(155,309)===blue && p(250,389)===white);
    await type(command);
    await keys('enter');
}

async function display(ui) {
    const {click,keys,until}=ui;
    await run(ui,'control desk.cpl,,3');
    await until('Display settings',p=>p(330,11)===blue && p(143,255)===blue && p(78,275)===0xfc00);
    await keys('down');
    await until('256 colours',p=>p(78,275)===blue && p(101,275)===0xfcfc);
    await click(249,413);
    await until('Display restart request',p=>p(410,191)===blue && p(285,272)===gray);
    await click(365,286); // Apply on the same restart as the sound card.
    await until('Desktop',p=>p(410,191)!==blue);
}

async function sound(ui) {
    const {c,click,until}=ui;
    await run(ui,'control');
    await until('Control Panel',p=>p(380,57)===blue && p(300,245)===white);
    const wizard = p => p(440,78)===blue;
    await click(246,256,true);
    await until('Add New Hardware',wizard);
    await click(378,356);
    await until('Detect hardware',p=>wizard(p) && p(238,242)===white);
    await click(238,242); // Select the card manually.
    await click(378,356);
    await until('Device classes',p=>wizard(p) && p(395,160)===white);
    await click(469,269);
    await until('Sound, video and game controllers',p=>p(305,157)===0 && p(300,157)===0);
    await click(293,209,true);
    await until('Manufacturers',p=>wizard(p) && p(163,224)===white && p(297,261)===white);
    await click(119,227);
    await until('Creative Labs',p=>p(163,224)===blue && p(297,261)===gray);
    await click(317,201,true); // Sound Blaster
    await until('Resources',p=>wizard(p) && p(164,224)===gray && p(450,225)===white);
    await click(454,235); // Default 388/220, DMA 1, IRQ 5.
    await until('Resource details',p=>wizard(p) && p(297,261)===white);
    await click(373,355);
    await until('Driver installed',p=>wizard(p) && p(297,261)===gray && p(450,225)===gray &&
        fs.existsSync(path.join(c,'WINDOWS/SYSTEM/MSSBLST.DRV')));
    await click(372,355);
}

export async function configure95(ui) {
    const {c,keys,until,untilFrame}=ui;
    const win=path.join(c,'WINDOWS');
    await display(ui);
    await sound(ui);
    await until('Hardware shutdown request',p=>p(410,190)===blue && p(244,282)===0 &&
        p(249,286)===0 && p(250,286)===gray && p(251,286)===0 && p(325,282)===white);
    await keys('enter');
    const logos=fs.readFileSync(path.join(win,'LOGOS.SYS'));
    await untilFrame('Win95 power off',frame=>matchesSafePowerOff(logos,frame));
    for(const [file,size] of [['MSSBLST.DRV',40464],['MSSBLST.VXD',17566]])
        assert.equal(fs.statSync(path.join(win,'SYSTEM',file)).size,size);
    assert.match(fs.readFileSync(path.join(win,'SYSTEM.DAT'),'latin1'),/mssblst\.vxd/i);
}
