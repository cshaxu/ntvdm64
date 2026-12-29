import path from 'node:path';
import { writeJson } from '../../support/fixture-process.mjs';
import { bootTools } from '../vdmboot/register-shared.mjs';
import { dosJourneys } from '../vdmboot/dos-family.mjs';
import { prepareImage } from './image.mjs';

const systems = [
    {version:'30', modes:['r','s']},
    {version:'31', modes:['s','s-vga']},
    {version:'32', modes:['s']}
];

export function register(context) {
    const {setupGate,prepareTask,join,report,wants,node,desktop,release,bootDisk,sourceArgs}=context;
    const {editors,relocate}=bootTools(context,'l4/editors');
    const gate=setupGate;
    const work=[];
    const groups=new Map(['win3-vdmboot-modes','patch-relocation'].filter(wants).map(name=>[name,[]]));
    const modes=groups.get('win3-vdmboot-modes'), paths=groups.get('patch-relocation');
    const task=(id,run,dependencies=[])=>prepareTask('L4',id,run,dependencies);
    // Declare all producers before expanding their readers. No cross-version barrier.
    const images=[];
    for(const {version:v,modes:variants} of systems) {
        const edit=wants('win'+v+'-vdmboot-windowed-editors');
        if(!edit && !modes && !(paths && v!=='32')) continue;
        const guest=(id,...args)=>node('test/integration/l4/guest.mjs',[...sourceArgs,'--boot-root',release,
            '--version',v,'--run-root',report(id),...args],{timeout:600000});
        const image=prepareImage(context,v,guest,relocate);
        const dependency=prepareTask('L4','install-'+v,image.ensure,[],image.check);
        images.push({v,variants,edit,guest,image,dependency});
    }
    for(const {v,variants,edit,guest,image,dependency} of images) {
        if(edit) work.push(editors(gate,v,image.disk,{dependsOn:[dependency]}));
        if(modes) for(const mode of variants) {
            const id='win'+v+'-'+mode;
            modes.push(task(id,()=>desktop.run(report('private-desktop.environment.txt'),
                ()=>guest(id,'--installed',image.disk,'--mode',mode)),[dependency]));
        }
        if(paths && v==='30') paths.push(dependency);
        if(paths && v==='31') paths.push(task('registry',()=>relocate('registry','--source',
            path.join(image.disk,'WINDOWS')),[dependency]));
    }
    if(wants('dos-vdmboot')) {
        const common=['--system32-root',context.sourceRuntime,...context.observerArgs,
            '--window-reader',context.WindowObserver,'--boot-root',release,
            '--dos-root',bootDisk('dos622'),'--dos330-root',bootDisk('dos330'),'--dos-family-root',bootDisk('dos')];
        work.push(gate('dos-vdmboot',lease=>join(dosJourneys.map(id=>lease(
            ()=>node('test/integration/l4/dos.mjs',[...common,'--journey',id,'--run-root',report('disk-'+id)],
                {timeout:900000}),'dos-'+id))),{group:true}));
    }

    if(paths) paths.push(task('links',()=>relocate('link')));
    for(const [name,dependsOn] of groups) work.push(gate(name,()=>writeJson(report(name+'.json'),dependsOn),{dependsOn}));
    return join(work);
}
