from pathlib import Path
import subprocess, pandas as pd, matplotlib.pyplot as plt
from IPython.display import display
if 'root' not in globals():root=Path.cwd()
frames=[]
for version in ['base','sparse']:
    opts=['-DTIGER_SPARSE'] if version=='sparse' else []
    for name in ['kat_test','benchmark']:
        exe=name+'_'+version
        subprocess.run(['g++','-std=c++17','-O3',*opts,('compare_bench.cpp' if name=='benchmark' else name+'.cpp'),'-o',exe,'-lcrypto'],cwd=root,check=True)
        if name=='kat_test':
            result=subprocess.check_output(['./'+exe],cwd=root,text=True)
            (root/(exe+'.txt')).write_text(result)
            print(version,result)
for trial,version in enumerate(['base','sparse','sparse','base']):
    subprocess.run(['./benchmark_'+version],cwd=root,check=True)
    df=pd.read_csv(root/'batch.csv')
    df['Version']=version
    df['Batch']=trial+1
    frames.append(df)
data=pd.concat(frames,ignore_index=True)
data.to_csv(root/'comparison_raw.csv',index=False)
ops=['KeyGen','Encaps','Decaps']
stats=data.melt(['Algorithm','Version','Trial','Batch'],ops,var_name='Operation',value_name='us').groupby(['Algorithm','Operation','Version']).us
assert (stats.count()==200).all()
res=stats.median().unstack().reindex(pd.MultiIndex.from_product([sorted(data.Algorithm.unique()),ops],names=['Algorithm','Operation']))
res['Speedup']=res['base']/res['sparse']
res.to_csv(root/'comparison.csv')
display(res.round(2))
fig,ax=plt.subplots(figsize=(9,4.5),layout='constrained')
res.Speedup.unstack()[ops].plot.bar(ax=ax,rot=0,color=['#175675','#138474','#bf5a32'],width=.8)
for bars in ax.containers: ax.bar_label(bars,fmt='%.1f',padding=3)
ax.set_ylim(0,res.Speedup.max()*1.3)
ax.set_title('Прискорення за медіаною часу · 200 вимірювань на варіант')
ax.set_xlabel('')
ax.set_ylabel('Базовий час / час із розрідженим множенням')
ax.legend(ncol=3,loc='upper left',frameon=False)
ax.axhline(1,color='grey',linestyle='--')
fig.savefig(root/'speedup.png',dpi=200)
plt.show()
plt.close(fig)
