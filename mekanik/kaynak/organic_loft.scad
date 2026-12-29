// Smooth-seeming parametric peanut/egg profile, no flat rectilinear side panels.
// Each station [z,width,depth]; Catmull–Rom interpolation, superelliptical cross sections.
function spow(x,p)=x<0?-pow(-x,p):pow(x,p);
function crr(a,b,c,d,t)=0.5*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t*t*t);
function sample_dim(p,i,t,k)=crr(p[max(0,i-1)][k],p[i][k],p[i+1][k],p[min(len(p)-1,i+2)][k],t);
function loft_rings(p,n)=[for(i=[0:len(p)-2],k=[0:n-1]) let(t=k/n)
 [p[i][0]+(p[i+1][0]-p[i][0])*t,max(.3,sample_dim(p,i,t,1)),max(.3,sample_dim(p,i,t,2))],p[len(p)-1]];
module oval_loft(p,exp=2.5,sub=4,ns=72){
 q=loft_rings(p,sub);nr=len(q);e=2/exp;
 pts=[for(i=[0:nr-1],j=[0:ns-1])let(a=j*360/ns)
 [q[i][1]/2*spow(cos(a),e),q[i][2]/2*spow(sin(a),e),q[i][0]]];
 fs=concat([[for(j=[0:ns-1])j]],
 [for(i=[0:nr-2],j=[0:ns-1])let(a=i*ns+j,b=(i+1)*ns+j,c=(i+1)*ns+(j+1)%ns,d=i*ns+(j+1)%ns) each [[a,b,c],[a,c,d]]],
 [[for(j=[ns-1:-1:0])(nr-1)*ns+j]]);
 polyhedron(points=pts,faces=fs,convexity=12);
}
module oval_plate(w,d,h,z=0,exp=2.5){
 translate([0,0,z])linear_extrude(height=h)polygon([for(a=[0:360/96:359]) [w/2*spow(cos(a),2/exp),d/2*spow(sin(a),2/exp)]]);
}
