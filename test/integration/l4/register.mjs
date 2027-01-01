import fs from 'node:fs';
import { bootTools } from '../boot-media/register-shared.mjs';
import { dosJourneys, kernels } from './journeys.mjs';
import { prepareImage } from './image.mjs';

const systems = [
    {version:'30', mode:'r-s'},
    {version:'31', mode:'s'},
    {version:'32', mode:'s'}
];

export function media(wants) {
    const editors = systems.some(({version}) => wants('win' + version + '-vdmboot-windowed-editors'));
    if (wants('dos-vdmboot')) return ['DOS', 'WIN16', ...(editors ? ['WIN32'] : []), ...Array.from(kernels.keys(), v => 'msdos' + v)];
    if (editors) return ['msdos622', 'DOS', 'WIN32'];
    return wants('win3-vdmboot-modes') ? ['msdos622'] : [];
}

export function register(context) {
    const {setupGate,prepareTask,join,report,wants,node,withDesktop,release,sourceArgs}=context;
    const editors=bootTools(context,'l4/editors');
    const gate=setupGate;
    const work=[];
    const modes=wants('win3-vdmboot-modes') ? [] : null;
    const task=(id,run,dependencies=[])=>prepareTask('L4',id,run,dependencies);
    // Declare all producers before expanding their readers. No cross-version barrier.
    const images=[], initial=new Map(context.products);
    let runtime;
    for(const {version:v,mode} of systems) {
        const edit=wants('win'+v+'-vdmboot-windowed-editors');
        if(!edit && !modes) continue;
        const guest=(id,...args)=>node('test/integration/l4/guest.mjs',[...sourceArgs,'--boot-root',release,
            '--version',v,'--run-root',report(id),...args],{timeout:600000});
        runtime ??= fs.readdirSync(context.sourceRuntime,{recursive:true}).sort();
        const image=prepareImage(context,v,guest,{runtime,initial});
        const dependency=prepareTask('L4','install-'+v,image.ensure,[],()=>{ image.check(); retire(); },image.pendingBytes);
        images.push({v,mode,edit,guest,image,dependency});
    }
    // Each reader is independent. Only retiring the proofs needs a
    // common view of inputs after the last installation.
    let remaining=images.length;
    function retire() {
        if (--remaining) return;
        const final=new Map();
        for (const {image} of images) image.verify(final);
        for (const {image} of images) image.publish();
    }
    for(const {v,mode,edit,guest,image,dependency} of images) {
        // Keep the real/standard transition on one disk. A standalone standard
        // mode and its enhanced desktop consume independent installation copies.
        const shared=edit && modes && mode==='r-s';
        if(edit) work.push(editors(gate,v,image.disk,{dependsOn:[dependency]},
            shared?['--prior-mode',mode]:[]));
        if(shared) modes.push('win'+v+'-vdmboot-windowed-editors');
        else if(modes) {
            const id='win'+v+'-'+mode;
            modes.push(task(id,()=>withDesktop(
                ()=>guest(id,'--installed',image.disk,'--mode',mode)),[dependency]));
        }
    }
    if(wants('dos-vdmboot')) {
        const common=['--system32-root',context.sourceRuntime,...context.observerArgs,
            '--window-reader',context.WindowObserver,'--boot-root',release];
        work.push(gate('dos-vdmboot',lease=>join(dosJourneys.map(id=>lease(
            ()=>node('test/integration/l4/dos.mjs',[...common,'--journey',id,'--run-root',report('disk-'+id)],
                {timeout:900000}),'dos-'+id))),{group:true}));
    }

    if(modes) work.push(gate('win3-vdmboot-modes',()=>{},{dependsOn:modes}));
    return join(work);
}
