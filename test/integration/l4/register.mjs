import { bootTools } from '../boot-media/register-shared.mjs';
import { dosJourneys, kernels } from './journeys.mjs';
import { prepareImage } from './image.mjs';

const systems = ['30','31','32'];

export function media(wants) {
    const editors = systems.some(version => wants('win' + version + '-vdmboot-windowed-editors'));
    if (wants('dos-vdmboot')) return ['DOS', 'WIN16', ...(editors ? ['WIN32'] : []), ...Array.from(kernels.keys(), v => 'msdos' + v)];
    if (editors) return ['msdos622', 'DOS', 'WIN32'];
    return [];
}

export function register(context) {
    const {setupGate,prepareTask,join,report,wants,node,release,sourceArgs}=context;
    const editors=bootTools(context,'l4/editors');
    const gate=setupGate;
    const work=[];
    const initial=new Map(context.products);
    for(const v of systems) {
        if(!wants('win'+v+'-vdmboot-windowed-editors')) continue;
        const guest=(id,...args)=>node('test/integration/l4/guest.mjs',[...sourceArgs,'--boot-root',release,
            '--version',v,'--run-root',report(id),...args],{timeout:600000});
        const image=prepareImage(context,v,guest,initial);
        const install=prepareTask('L4','install-'+v,image.ensure,[],undefined,image.pendingBytes);
        work.push(editors(gate,v,image.disk,{dependsOn:[install]}));
    }
    if(wants('dos-vdmboot')) {
        const common=['--system32-root',context.sourceRuntime,...context.observerArgs,
            '--window-reader',context.WindowObserver,'--boot-root',release];
        work.push(gate('dos-vdmboot',lease=>join(dosJourneys.map(id=>lease(
            ()=>node('test/integration/l4/dos.mjs',[...common,'--journey',id,'--run-root',report('disk-'+id)],
                {timeout:900000}),'dos-'+id))),{group:true}));
    }

    return join(work);
}
