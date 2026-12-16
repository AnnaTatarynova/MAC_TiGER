import pandas as pd
import matplotlib.pyplot as plt
from IPython.display import display
import subprocess, platform
from pathlib import Path
if 'root' not in globals(): root=Path.cwd()
df=pd.read_csv(root/'timings.csv')
ops=['KeyGen','Encaps','Decaps']
levels=['TiGER128','TiGER192','TiGER256']
assert len(df)==300 and (df[ops]>0).all().all()
assert all(sorted(df[df.Algorithm==a].Trial)==list(range(1,101)) for a in levels)
long=df.melt(['Algorithm','Trial'],var_name='Operation',value_name='us')
summary=long.groupby(['Algorithm','Operation']).us.agg(['count','mean','median','std',lambda x:x.quantile(.95)])
summary.columns=['N','Mean_us','Median_us','SD_us','P95_us']
summary=summary.reindex(pd.MultiIndex.from_product([levels,ops],names=['Algorithm','Operation'])).reset_index()
summary.to_csv(root/'summary.csv',index=False)
display(summary.round(2))
cpu=next((s.split(':',1)[-1].strip() for s in Path('/proc/cpuinfo').read_text().splitlines() if 'model name' in s),platform.machine())
env=[cpu,platform.platform(),subprocess.check_output(['g++','--version'],text=True).splitlines()[0],subprocess.check_output(['openssl','version'],text=True).strip(),'C++17 -O3 | steady_clock | 5 warmups + 100 trials per level | single thread | RNG included']
(root/'environment.txt').write_text(chr(10).join(env))
print(*env,sep=chr(10))
for field,title,name in [('Mean_us','Середній час операції','mean'),('Median_us','Медіанний час операції','median')]:
    table=summary.pivot(index='Algorithm',columns='Operation',values=field).loc[levels,ops]/1000
    fig,ax=plt.subplots(figsize=(9,4.8),layout='constrained')
    table.plot.bar(ax=ax,color=['#155779','#158276','#C15C31'],width=.8,rot=0)
    for bars in ax.containers: ax.bar_label(bars,fmt='%.3f',padding=3,fontsize=9)
    ax.set_ylim(0,table.max().max()*1.28)
    ax.set_axisbelow(True)
    ax.grid(axis='y',alpha=.18)
    ax.set_xlabel('')
    ax.set_ylabel('Час, мс')
    ax.set_title(title+' · 100 повторів',loc='left',weight='bold')
    ax.legend(ncol=3,frameon=False,loc='upper left')
    ax.spines[['top','right']].set_visible(False)
    fig.savefig(root/(name+'.png'),dpi=200)
    plt.show()
    plt.close(fig)
