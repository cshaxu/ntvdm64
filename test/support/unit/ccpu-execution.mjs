import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

function worker(image, required, cases, extra = {}) {
    return {
        worker: true, component: 'mvdm-host', testKind: 'unit', target: image + '.exe',
        map: { file: image + '.exe.map', required }, inOutput: true, timeout: 60000,
        cases: cases.map(item => ({ image, markerOnStderr: true, ...item })),
        ...extra
    };
}

const cpu = /_c_cpu_simulate\s+.*original-ccpu386:c_main\.obj/;
const bitFaults = [
    [-1, 0, 1, '00000000'],
    [14, 7, 1, '7ffe0ffc'], [14, 6, 1, '7ffe0ffc'], [14, 7, 1, '7ffe0ffc'], [14, 7, 1, '7ffe0ffc'],
    [-1, 0, 0, '00000000'],
    [14, 7, 1, '7ffe0ffe'], [14, 7, 1, '7ffe1001'], [14, 6, 1, '7ffe1001'], [14, 7, 1, '7ffe1000'],
    [14, 6, 1, '7ffe1000'], [14, 7, 1, '7ffe1002'], [14, 6, 1, '7ffe1002']
];
const farOwners = { validate_far_dest: 'c_xfer', descriptor_super_type: 'c_bsic', xtrn2phy: 'c_tlb',
    phy_w32: 'ccpusas4', sas_init: 'ccpusas4', sas_term: 'ccpusas4', c_cpu_init: 'c_main' };

// One physical launch, one ordered diagnostic and elapsed time per selected case.
export function cpuMatrix(cases) {
    return [{
        image: cases[0].image, name: 'matrix-' + cases[0].name, markerOnStderr: true,
        args: cases.flatMap(item => item.args),
        measurements(witness) {
            const rows = witness.split(/^matrix ([0-9 ]+) us=(\d+)\r?$/m);
            assert.equal(rows.length, 3 * cases.length + 1);
            return cases.map((item, i) => {
                assert.match(rows[3 * i], item.marker);
                assert.equal(rows[3 * i + 1], item.args.join(' '));
                return {case: item.name, elapsedMs: Number(rows[3 * i + 2]) / 1000};
            });
        }
    }];
}

function* ports() {
    for (let scenario = 0; scenario <= 10; ++scenario) {
        for (const width of [1, 2, 4]) {
            for (const [form, repeat] of scenario >= 7 ? [[2, 2]] : [[0, 1], [1, 1], [2, 0], [2, 2], [3, 1]]) {
                const args = [scenario, width, form, repeat].map(String);
                const units = width * repeat;
                const expected = scenario >= 7 ? 'result=1 ' : scenario === 0 || scenario === 2 ?
                    'vector=-1 error=0 ip=0000 reads=' + units + ' writes=' + units +
                        ' first=' + (repeat ? '5a' : '00') + ' result=1' :
                    'vector=13 error=0 ip=' + (form === 2 ? '800c' : '8009') + ' reads=0 writes=0 first=00 result=1';
                yield { name: args.join('-'), args, marker: new RegExp(expected) };
            }
        }
    }
}

const pic = [/_ica_intack\s+.*original-softpc-system:ica\.obj\s*$/m, /_ica_outb\s+.*original-softpc-system:ica\.obj\s*$/m];
const picEvidence = {
    timeout: 10000, evidence: true, frozenInputs: ['src/mvdm-host/softpc.new/base/system/ica.c'],
    generatedInputs: ['build.ninja'],
    audit(cache) {
        const graph = fs.readFileSync(path.join(cache, 'build.ninja'), 'utf8');
        assert.match(graph, /\/DNTVDM\b/);
        assert.match(graph, /\/DCPU_40_STYLE\b/);
        assert.doesNotMatch(graph, /\/DCPU_30_STYLE\b/);
    }
};
export const cpuExecution = {
    'ccpu-thread-lifecycle': worker('ccpu-thread-lifecycle-test', [cpu], [{ markers: [
        /CCPU host WINAPI natural return and WOW owner OK/, /CCPU thread lifecycle normal-and-abnormal OK/
    ] }]),
    'cpu40-descriptor-domain': worker('cpu40-descriptor-domain-fixture', [/_DpmiCpu40GetDosxIdtDescriptor\b/],
        [{ recordExit: true }]),
    'original-external-memory': worker('original-external-memory-test', [/_VdmAddVirtualMemory\b/], [{ markers: [
        /original DPMI allocation outside reserved XMS span PASS/,
        /original SAS external reversed-page loads\/stores\/move PASS/,
        /native EMS original copy across 16KiB windows and handle balance PASS/,
        /real DIB GDI\/guest bidirectional sharing PASS/,
        /original add\/remove unaligned sharing and normal-backing PASS/
    ] }]),
    'ccpu-bit-fault': worker('ccpu-bit-fault-test', [cpu, /_host_exint_hook\s+.*ccpu_bit_fault_fixture\.obj/],
        bitFaults.map(([vector, error, carry, cr2], index) => ({
            name: 'case-' + index, args: [String(index)], timeout: 30000,
            marker: new RegExp('vector=' + vector + ' error=' + error + ' cf=' + carry + ' cr2=' + cr2 + ' result=1')
        })), { matrix: true, executions: cpuMatrix }),
    'ccpu-bit-matrix': worker('ccpu-bit-matrix-test', [cpu, /_host_exint_hook\s+.*ccpu_bit_matrix_fixture\.obj/], [
        { image: 'ccpu-bit-native-oracle', markerOnStderr: false, markers: [
            /BITMEM NEGATIVE BTS\/BTR PASS/, /BITMEM WORD BOUNDARIES PASS count=9/, /BITMEM DWORD BOUNDARIES PASS count=9/,
            /BITMEM WORD FAMILY PASS cases=36/, /BITMEM DWORD FAMILY PASS cases=36/
        ] },
        ...Array.from({ length: 120 }, (_, i) => i).filter(i => i !== 1 && i !== 5).map(number => ({
            name: 'case-' + number, number, marker: new RegExp('bit case=' + number + ' fault=-1 ')
        }))
    ], {
        matrix: true, targets: ['ccpu-bit-native-oracle.exe', 'ccpu-bit-matrix-test.exe'],
        executions(cases) {
            const runs = cases.filter(item => item.number == null);
            const bits = cases.filter(item => item.number != null);
            if (bits.length) runs.push({
                image: bits[0].image, name: 'bits', markerOnStderr: true,
                env: {...process.env, CCPU_BIT_CASE: bits.map(item => item.number).join(',')},
                measurements(witness) {
                    const rows = [...witness.matchAll(/^bit pass=(\d+) us=(\d+)\r?$/gm)];
                    assert.deepEqual(rows.map(row => Number(row[1])), bits.map(item => item.number));
                    return bits.map((item, i) => {
                        assert.match(witness, item.marker);
                        return {case: item.name, elapsedMs: Number(rows[i][2]) / 1000};
                    });
                }
            });
            return runs;
        },
        generatedInputs: ['obj/ccpu/c_main.obj']
    }),
    'ccpu-far-exception': worker('ccpu-far-exception-test', [
        /_host_exint_hook\s+.*ccpu_far_exception_fixture\.obj/i,
        ...Object.entries(farOwners).map(([symbol, file]) =>
            new RegExp('^[ \\t]*[0-9a-f]+:[0-9a-f]+\\s+_' + symbol + '\\s+[^\\r\\n]*original-ccpu386:' + file + '\\.obj[ \\t]*\\r?$', 'im'))
    ], [
        { name: 'invalid', marker: /vector=13 error=8 cr2=12345000 valid=0/ },
        { name: 'valid', args: ['valid'], marker: /vector=0 error=0 cr2=12345000 valid=1/ }
    ], { matrix: true, generatedInputs: ['obj/ccpu/c_xfer.obj'] }),
    'ccpu-port-privilege': worker('ccpu-port-privilege', [
        cpu, /_IN8\s+.*original-ccpu386:in\.obj/, /_OUT8\s+.*original-ccpu386:out\.obj/,
        /_io_connect_port\s+.*original-softpc-support:ios\.obj/, /_host_exint_hook\s+.*ccpu-port-privilege\.obj/
    ], [...ports()], { matrix: true, executions: cpuMatrix, generatedInputs: ['obj/tests/ccpu-port-privilege.obj', 'original-ccpu386.lib', 'original-softpc-support.lib'] }),
    'slave-bios-eoi': worker('slave-bios-eoi-test', [
        ...pic, /_D11_int\s+.*original-softpc-bios:slave_bs\.obj/, /_SoftPcEoi\s+.*original-softpc-host-fixture-roots:nt_eoi\.obj/
    ], [{ marker: /SLAVE_BIOS_EOI checks=[1-9]\d* failures=0/ }], {
        timeout: 15000, generatedInputs: ['original-softpc-bios.lib', 'original-softpc-system.lib']
    }),
    'keyboard-controller-pic': worker('keyboard-controller-pic-test', [
        ...pic, ...['kbd_inb', 'kbd_outb', 'KbdEOIHook'].map(symbol =>
            new RegExp('_' + symbol + '\\s+.*original-softpc-keymouse:keyba\\.obj\\s*$', 'm'))
    ], [{ markers: [/KEYBOARD_PIC_PROFILE assertions=134 failures=0/, /PASS actual INTACK\/EOI/,
        /RESEND value=2f origin=0/, /HELD 1\/2\/2/, /PASS early EOI retains unread port-60 byte/,
        /PASS PIC reset cancels rather than early-acknowledges/,
        /PASS physical Alt\+Enter and following key through controller\/PIC/] }], {
        ...picEvidence, frozenInputs: [...picEvidence.frozenInputs, 'src/mvdm-host/softpc.new/base/keymouse/keyba.c']
    }),
    'pic-reset-eoi': worker('pic-reset-eoi-test', [
        ...pic, /_RtcIntEoiHook\s+.*original-softpc-system:cmosnt\.obj\s*$/m,
        /_MouseEoiHook\s+.*original-softpc-host-fixture-roots:nt_mouse\.obj\s*$/m,
        /_FlushMouseEvents\s+.*original-softpc-host-fixture-roots:nt_event\.obj\s*$/m
    ], [{ markers: [/PIC_RESET_EOI assertions=24 failures=0/, /PASS PIC reset retires pending and in-service master ownership/,
        /PASS PIC reset retains controller-local cascade ownership/, /PASS PIC reset distinguishes callback-requeued ownership/,
        /PASS PIC automatic EOI leaves no stale reset ownership/, /PASS actual RTC reset cancellation and periodic requeue/,
        /PASS actual mouse reset cancellation flushes without requeue/] }], {
        ...picEvidence,
        generatedInputs: ['pic-reset-eoi-test.exe', 'pic-reset-eoi-test.exe.map', 'build.ninja']
    })
};
