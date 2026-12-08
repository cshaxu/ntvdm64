import fs from 'node:fs';
import path from 'node:path';

const [output, base, ...extra] = process.argv.slice(2);
if (!output || !base || extra.length) {
    console.error('Usage: cvidc.mjs output-header softpc-base-root');
    process.exit(64);
}

const read = name => fs.readFileSync(path.join(base, name), 'latin1');
const trim = value => value.replace(/^[ \t\r\n]+|[ \t\r\n]+$/g, '');

function requireMatch(text, pattern, group = 0) {
    const match = pattern.exec(text);
    if (!match) throw Error('Required original metadata missing: ' + pattern);
    return match[group];
}

function writeChanged(file, text) {
    const bytes = Buffer.from(text, 'latin1');
    if (fs.existsSync(file) && fs.readFileSync(file).equals(bytes)) return;
    const pending = file + '.' + process.pid + '.tmp';
    fs.writeFileSync(pending, bytes, { flag: 'wx' });
    try {
        fs.renameSync(pending, file);
    } finally {
        fs.rmSync(pending, { force: true });
    }
}

const publicNames = new Map(Object.entries({
    Simulate: 'c_cpu_simulate', Interrupt: 'c_cpu_interrupt', ClearHwInt: '0',
    EndOfApplication: 'c_cpu_EOA_hook', Terminate: 'c_cpu_terminate', Initialise: 'c_cpu_init',
    SetQuickEventCount: 'c_cpu_q_ev_set_count', GetQuickEventCount: 'c_cpu_q_ev_get_count',
    CalcQuickEventInstTime: 'c_cpu_calc_q_ev_inst_for_time', InitIOS: '0',
    DefineInb: '0', DefineInw: '0', DefineInd: '0', DefineOutb: '0', DefineOutw: '0', DefineOutd: '0',
    GetJumpCalibrateVal: 'mvdm_cvidc_get_jump_calibration',
    GetJumpInitialVal: 'mvdm_cvidc_get_jump_restart', SetJumpInitialVal: 'mvdm_cvidc_set_jump_restart',
    SetEOIEnable: 'setEOIEnableAddr', SetAddProfileData: 'setAddProfileDataPtr',
    SetMaxProfileData: 'setMaxProfileDataAddr', GetAddProfileDataAddr: 'getAddProfileDataAddr',
    PurgeLostIretHookLine: 'PurgeLostIretHookLine', SetSTATUS: 'mvdm_cvidc_set_status',
    SetAC: '0', GetAC: '0', GetET: '0', GetNE: '0', GetWP: '0'
}));
const privateNames = new Map([
    'InitNanoCpu', 'PrepareBlocksToCompile', 'GrowRecPool', 'BpiCompileBPI',
    'FmDeleteAllStructures', 'GetSadInfoTable', 'GetCpuState', 'SetCpuState',
    'SetRegConstraint', 'TrashIntelRegisters', 'ConstraintsFromUnivEpcPtr', 'ConstraintsFromUnivHandle'
].map(name => [name, '0']));

function emit(macro, slots, special) {
    const continuation = ' \\\n';
    const lines = slots.map(name => '    X(' + name + ', ' +
        (special.get(name) ?? 'c_' + name[0].toLowerCase() + name.slice(1)) + ')');
    return '#define ' + macro + '(X)' + continuation + lines.join(continuation) + '\n';
}

try {
    const metadata = read('cvidc/c2cpusad.h');
    const groupMatches = [...metadata.matchAll(/char\s*\*\s*(\w+)\[\]\s*=\s*\{([\s\S]*?)\};/g)].slice(0, 2);
    const groups = new Map(groupMatches.map(([, name, body]) =>
        [name, [...body.matchAll(/"([A-Za-z0-9_]+)"/g)].map(row => row[1])]));
    const pub = groups.get('CpuVectorNames');
    const priv = groups.get('CpuPrivateVectorNames');
    if (!pub?.length || !priv?.length) throw Error('Missing original CPU vectors');
    const binding = '/* Generated from original cvidc/c2cpusad.h. Do not edit. */\n' +
        '/* public=' + pub.length + '; private=' + priv.length + ' */\n' +
        emit('MVDM_CVIDC_CPU_PUBLIC_SLOTS', pub, publicNames) +
        emit('MVDM_CVIDC_CPU_PRIVATE_SLOTS', priv, privateNames);

    const declarations = [...read('cvidc/cpu4gen.h').matchAll(/(?:^|\n)\s*IMPORT[^\r\n;]*\bc_[A-Za-z0-9_]+[^\r\n;]*;/g)];
    if (declarations.length !== 197) throw Error('Original CPU declaration count changed');
    const sasEnum = requireMatch(read('inc/sas.h'), /typedef\s+enum\s*\{\s*SAS_RAM\s*,[\s\S]*?\}\s*SAS_MEM_TYPE\s*;/);
    const sasVector = requireMatch(read('../../../compat/include/generated/x86/prod/sas4gen.h'),
        /^[\s\S]*?extern\s+struct\s+SasVector\s+Sas\s*;/);
    if (/(?:^|\n)\s*#\s*(if|ifdef|ifndef|elif)\b/.test(sasVector)) throw Error('Original SAS vector prefix changed');
    const providers = '/* Original selected CPU/SAS declarations; generated, do not edit. */\n' +
        sasEnum + '\n' + sasVector + '\n' + declarations.map(row => trim(row[0]) + '\n').join('');

    const video = read('cvidc/evidgen.h');
    const setters = ['sinit011', 'sinit012', 'sinit013'].map(name => read('cvidc/' + name + '.c')).join('\n');
    const accessors = [...read('cpu/src/evid/vglob.c').matchAll(/setVideo(\w+) IFN1\(([^,]+), value\)/g)];
    if (accessors.length !== 38) throw Error('Original video accessor profile changed');
    let cases = '/* Test offsets extracted from original generated setters, not vglob field layout. */\n';
    for (const [, name, type] of accessors) {
        requireMatch(video, new RegExp('([\\w]+(?:\\s*\\*)?)\\s*\\(\\*GetVideo' + name + '\\)'), 1);
        const label = new RegExp('case\\s+S_\\d+_CiSetVideo' + name + '_\\w+_id\\s*:').exec(setters);
        if (!label) throw Error('Original setter missing for ' + name);
        const following = setters.slice(label.index + label[0].length);
        const end = following.search(/\bcase\s/);
        const body = end < 0 ? following : following.slice(0, end);
        const offset = /&\(r20\)\)\s*=\s*\(IS32\)\((\d+)\)/.exec(body)?.[1];
        if (offset === undefined) throw Error('Original setter offset missing for ' + name);
        cases += 'CHECK_FIELD(' + name + ', ' + trim(type) + ', ' + offset + ');\n';
    }
    const plane = requireMatch(read('inc/egaports.h'),
        /#ifdef[ \t]+V7VGA[\s\S]*?(?:^|\n)(#define[ \t]+EGA_PLANE_SIZE[ \t]+[^\r\n]+)/, 1);
    const directory = path.dirname(output);
    fs.mkdirSync(directory, { recursive: true });
    writeChanged(output, binding);
    writeChanged(path.join(directory, 'cvidc_selected_providers.inc'), providers);
    writeChanged(path.join(directory, 'v7_selected_plane.h'), plane + '\n');
    writeChanged(path.join(directory, 'cvidc_accessor_cases.inc'), cases);
} catch (error) {
    console.error('CVID projection failed: ' + error.message);
    process.exitCode = 1;
}
