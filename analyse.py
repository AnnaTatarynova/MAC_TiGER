import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
df=pd.read_csv('raw.csv')
ops=['KeyGen','Encaps','Decaps']
assert len(df)==900 and (df[ops]>0).all().all()
groups=df.groupby(['Level','Variant'],sort=True)
assert len(groups)==9
for (level,variant),g in groups:
    assert sorted(g.Trial)==list(range(1,101))
    assert (g[['PK','SK','CT','SS']].nunique()==1).all()
    assert (g[['PK','SK','CT','SS']]>0).all().all()
summary=groups[ops].median().round(3)
sizes=groups[['PK','SK','CT','SS']].first()
summary.to_csv('medians_us.csv')
sizes.to_csv('sizes_bytes.csv')
print(summary, sizes,sep=chr(10))
fig,axes=plt.subplots(1,3,figsize=(11,4.3),layout='constrained',sharey=True)
colors=['#245576','#047567','#BD5728']
for ax,(level,ml) in zip(axes,[(128,512),(192,768),(256,1024)]):
    subset=summary.loc[level].loc[['Sparse','ML-KEM-'+str(ml)]]
    subset.index=['TiGER'+str(level),'ML-KEM-'+str(ml)]
    subset.plot.bar(ax=ax,color=colors,rot=0,width=.8,legend=False)
    for bar in ax.containers:ax.bar_label(bar,fmt='%.1f',fontsize=8,padding=2)
    ax.set_xlabel('')
    ax.set_axisbelow(True)
    ax.grid(axis='y',alpha=.2)
    ax.spines[['right','top']].set_visible(False)
axes[0].set_ylabel('Медіана часу, мкс')
axes[0].set_ylim(0,summary.drop('Base',level=1).max().max()*1.2)
axes[0].legend(frameon=False,loc='upper left')
fig.suptitle('TiGER із розрідженим множенням та ML-KEM OpenSSL  ·  100 повторів')
fig.savefig('comparison.png',dpi=200)
