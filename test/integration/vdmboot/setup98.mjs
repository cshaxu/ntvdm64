import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { matchesSafePowerOff } from '../ntvdm64-386/safe-power-off.mjs';

const blue=0xa8, white=0xfcfcfc, gray=0xc0c4c8;

export function verifyDetection(c) {
    const log=fs.readFileSync(path.join(c,'DETLOG.TXT'),'latin1');
    assert(/^SkipList=$/m.test(log) && /^DetectList=$/m.test(log),'Win98 expected unrestricted detection');
    assert(/Caller=DETECTDPTISA, rcQuery=0\r?\n\tIO=1f0-1f8/i.test(log),'Missing primary ATA probe');
    assert(log.includes('Detected: *PNP0600\\'),'Missing IDE controller');
    assert(/Caller=DETECTSB, rcQuery=0\r?\n\tIO=220-22f/i.test(log),'Missing Sound Blaster probe');
    // Setup also reports an earlier, bus-only pass. Require completion after audio discovery.
    const audio=log.indexOf('Detected: *PNPB001\\');
    assert(audio>=0,'Missing Sound Blaster');
    assert(log.indexOf('Devices detected:',audio)>audio,'Incomplete Win98 hardware detection');
}

export async function install98(ui) {
    const {phase,done,until,keys}=ui;
    if(phase===1)return copyFiles(ui);
    if(phase===4)return firstDesktop(ui);
    if(phase===3) {
        await until('Time zone',p=>p(591,118)===blue && p(332,171)===blue &&
            p(300,250)===0xa854 && p(420,410)===white && p(432,429)===0,null);
        await keys('enter');
    }
    while(!done())await delay(250);
    return 'restart';
}

// MPRSERV's first logon has two vertically aligned edit boxes. Their
// position moves with the dialog, their baselines are 18 dialog units apart.
function logon(p) {
    for(let y=120;y<320;y++) {
        if(p(370,y)!==white || p(395,y)!==white || p(370,y+14)!==gray)continue;
        if(p(370,y+27)===white && p(395,y+27)===white && p(370,y+41)===gray &&
            p(250,y+14)===gray && p(430,y+14)===gray)return true;
    }
    return false;
}

async function startMenu({click,until}) {
    await click(22,464);
    await until('Start menu',p=>p(9,200)===blue && p(9,320)===blue &&
        p(164,367)===gray && p(88,430)===gray);
}

async function controlPanel(ui,applet) {
    await startMenu(ui);
    await ui.keys('r');
    await ui.until('Run',p=>p(165,303)===blue && p(270,380)===white);
    await ui.type('control '+applet);
    await ui.keys('enter');
}

async function sound(ui) {
    const {click,keys,until}=ui;
    // Setup found the card and DMA 1 but reports code 16 without an IRQ.
    await controlPanel(ui,'sysdm.cpl,,1');
    await until('Sound Blaster resources missing',p=>p(298,8)===blue &&
        p(79,227)===0xfcfc00 && p(304,290)===white);
    await click(170,223,true);
    await until('Sound Blaster properties',p=>p(340,64)===blue && p(340,230)===gray);
    await click(162,87);
    await until('Resources',p=>p(65,227)===0xfc && p(300,255)===white && p(288,293)===white);
    await click(282,302);
    // Manual configuration starts on IRQ 3, shared by COM2 and COM4.
    await until('IRQ conflict',p=>p(67,264)===0xfc0000 && p(56,159)===0);
    await click(57,160);
    await until('Manual resources',p=>p(56,159)===white && p(67,264)===0xfc0000);
    await click(95,263,true);
    await until('Edit IRQ',p=>p(246,109)===blue && p(141,281)===blue && p(279,283)===white);
    await keys('up');
    await until('IRQ 05',p=>p(146,277)===0 && p(145,279)===0 && p(148,284)===0 && p(149,280)===white);
    await keys('enter');
    await until('IRQ assigned',p=>p(119,266)===blue && p(62,264)===blue && p(340,64)===blue);
    await click(260,428);
    await until('Hardware shutdown request',p=>p(380,182)===blue && p(130,276)===gray);
    await keys('n');
    await until('Device Manager',p=>p(380,182)===white && p(183,223)===blue && p(298,8)===blue);
    await click(275,430);
    await until('System properties closed',p=>p(298,8)!==blue && p(54,461)===0x84888c);
}

async function display(ui) {
    const {click,keys,until}=ui;
    await controlPanel(ui,'desk.cpl');
    await until('Display properties',p=>p(330,11)===blue && p(220,106)===0x54a8a8);
    await click(328,36);
    await until('Video Seven 16 colors',p=>p(180,321)===blue && p(90,342)===0xfcfc00);
    await keys('down');
    await until('256 colors',p=>p(90,342)===0xfc0000 && p(124,345)===0xfc00 && p(166,343)===0xfc);
    await click(244,428);
    await until('Display restart request',p=>p(380,199)===blue && p(183,246)===gray &&
        p(290,268)===gray);
    await keys('n');
    await until('Display properties closed',p=>p(410,290)===white && p(54,461)===0x84888c);
}

async function firstDesktop(ui) {
    const {c,until,untilFrame,keys,click}=ui;
    // Let Active Setup finish. Leave Welcome enabled for subsequent starts.
    const welcome=p=>p(549,76)===0 && p(530,365)===white &&
        p(499,400)===gray && p(170,172)===0 && p(54,461)===0x84888c;
    let ready;
    await until('First logon or desktop',p=>(ready=welcome(p)) || logon(p),null);
    if(!ready) {
        await keys('enter');
        await until('First desktop',welcome,null);
    }
    await sound(ui);
    await display(ui);
    await startMenu(ui);
    await click(95,435);
    await until('Shut down Windows',p=>p(360,125)===blue && p(420,135)===blue &&
        p(200,205)===gray && p(370,182)===gray && p(320,230)===gray);
    await keys('s','enter');
    const logos=fs.readFileSync(path.join(c,'WINDOWS/LOGOS.SYS'));
    await untilFrame('Win98 power off',frame=>matchesSafePowerOff(logos,frame));
}

async function copyFiles({begin,until,keys,click,type,kit}) {
    await begin();
    const advance=async(label,match,timeout)=>{
        await until(label,p=>p(120,53)===blue && p(420,434)===0 && match(p),timeout);
        await keys('enter');
    };
    await until('Welcome',p=>p(154,99)===blue && p(182,363)===white &&
        p(435,380)===0 && p(468,387)===gray && p(456,406)===0);
    await keys('enter');
    const license=p=>p(235,388)===white && p(230,183)===0x84888c && p(627,256)===gray;
    await until('License',p=>p(120,53)===blue && p(235,364)===white && license(p));
    await click(235,364);
    await advance('License accepted',license);
    await until('Product identification',p=>p(76,102)===0 && p(345,323)===white &&
        p(572,323)===white && p(490,321)===0);
    await type(fs.readFileSync(path.join(kit,'README.TXT'),'ascii').trim().replaceAll('-',''));
    await keys('enter');
    await advance('Default directory',p=>p(255,183)===0 && p(255,219)===white);
    await advance('Typical installation',p=>p(271,175)===0 && p(271,231)===white && p(271,287)===white,240000);
    await until('User information',p=>p(305,185)===0 && p(314,233)===0 && p(321,201)===white && p(322,242)===white);
    await type('ntvdm');
    await advance('User name',p=>p(311,199)===0 && p(318,199)===0 && p(346,199)===0);
    await advance('Recommended components',p=>p(255,304)===0 && p(255,337)===white && p(309,299)===0);
    await advance('Network identity',p=>p(332,192)===blue && p(372,191)===blue && p(527,286)===white);
    await advance('China',p=>p(493,382)===blue && p(517,315)===white);
    await advance('Copy files',p=>p(240,87)===0 && p(388,216)===0 && p(400,215)===0 && p(493,382)===gray);
    // The original copy phase ends at an explicit restart prompt, without a countdown.
    await until('Confirm restart',p=>p(165,184)===blue && p(483,182)===blue &&
        p(271,277)===0 && p(355,293)===0 && p(307,270)===gray,null);
    await keys('enter');
}
