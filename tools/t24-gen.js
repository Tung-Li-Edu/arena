// 24 點題庫分類表產生器：把 1–13 的 1820 組四張牌（a≤b≤c≤d 的順序）逐一分類
// 用法：node tools/t24-gen.js  → 輸出一行 1820 個字元，貼到 index.html 的 T24_CLASS
//   x = 無解
//   e = 簡單：有一條「切入點」直接的算法（只用 + ×、一次減法、或兩張牌直接相除）
//   h = 困難：每一種算法都要「拿算出來的數再去除」、兩次以上減法、或中途出現負數
//   f = 困難（分數）：每一種算法中途都一定會出現分數，例如 8÷(3−8÷3)
const gcd=(a,b)=>{a=Math.abs(a);b=Math.abs(b);while(b){[a,b]=[b,a%b];}return a;};
const F=(n,d=1,o=false)=>{ if(d<0){n=-n;d=-d;} const g=gcd(n,d)||1; return {n:n/g,d:d/g,o}; };
// 每一步的「切入點難度」：加、乘 0；減 1；
//   除：相同兩數相除得 1 算 0、兩張原本的牌直接相除算 1、拿算出來的數去除（或除以算出來的數）算 1.5；
//   出現分數 +4、出現負數 +3。取所有算法中最小的總和
function minScore(nums){ let best=99;
  const rec=(arr,sc)=>{ if(sc>=best) return; if(arr.length===1){ if(arr[0].n===24&&arr[0].d===1) best=sc; return; }
    for(let i=0;i<arr.length;i++)for(let j=0;j<arr.length;j++){ if(i===j) continue; const a=arr[i],b=arr[j], rest=arr.filter((_,k)=>k!==i&&k!==j);
      const cand=[]; if(i<j){ cand.push([F(a.n*b.d+b.n*a.d,a.d*b.d),0]); cand.push([F(a.n*b.n,a.d*b.d),0]); }
      cand.push([F(a.n*b.d-b.n*a.d,a.d*b.d),1]);
      if(b.n) cand.push([F(a.n*b.d,a.d*b.n),a.n===b.n&&a.d===b.d?0:(a.o&&b.o?1:1.5)]);
      for(const [v,c] of cand) rec([...rest,v],sc+c+(v.d!==1?4:0)+(v.n<0?3:0)); } };
  rec(nums.map(n=>F(n,1,true)),0); return best; }
let out='';
for(let a=1;a<=13;a++)for(let b=a;b<=13;b++)for(let c=b;c<=13;c++)for(let d=c;d<=13;d++){
  const m=minScore([a,b,c,d]);
  out+= m===99?'x': m>=9?'f': m>=1.5?'h':'e';
}
console.log(out);
