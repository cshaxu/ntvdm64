import { writeJson } from '../../support/fixture-process.mjs';
import { bootTools } from '../vdmboot/register-shared.mjs';
import { dosJourneys } from '../vdmboot/dos-family.mjs';
import { prepareImage } from './image.mjs';

const systems = [
    {version:'30', mode:'r-s', migration:'win30'},
    {version:'31', mode:'s', migration:'registry'},
    {version:'32', mode:'s'}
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
    for(const {version:v,mode,migration} of systems) {
        const edit=wants('win'+v+'-vdmboot-windowed-editors');
        if(!edit && !modes && !(paths && migration)) continue;
        const guest=(id,...args)=>node('test/integration/l4/guest.mjs',[...sourceArgs,'--boot-root',release,
            '--version',v,'--run-root',report(id),...args],{timeout:600000});
        const image=prepareImage(context,v,guest,relocate);
        const dependency=prepareTask('L4','install-'+v,image.ensure,[],image.check);
        images.push({v,mode,edit,guest,image,dependency,migration});
    }
    for(const {v,mode,edit,guest,image,dependency,migration} of images) {
        // The short modes can return to DOS and start the enhanced desktop
        // on the same disk. Profile/DDE own a separate Windows configuration.
        const shared=edit && modes && v!=='31';
        if(edit) work.push(editors(gate,v,image.disk,{dependsOn:[dependency]},
            shared?['--prior-mode',mode]:[]));
        if(shared) modes.push('win'+v+'-vdmboot-windowed-editors');
        else if(modes) {
            const id='win'+v+'-'+mode;
            modes.push(task(id,()=>desktop.run(report('private-desktop.environment.txt'),
                ()=>guest(id,'--installed',image.disk,'--mode',mode)),[dependency]));
        }
        if(paths && migration) paths.push(task(migration,()=>image.migrate(migration),[dependency]));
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
