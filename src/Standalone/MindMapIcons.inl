// Author in a 24-unit square. GDI paths inherit neither a bitmap nor a fill.
void DrawMapIcon(HDC dc,RECT r,int command,COLORREF ink)
{
    const int saved=SaveDC(dc);
    const int side=MulDiv((std::min)(r.right-r.left,r.bottom-r.top),3,5);
    HPEN pen=CreatePen(PS_SOLID,(std::max)(1,MulDiv(side,2,24)),ink);
    SelectObject(dc,pen);SelectObject(dc,GetStockObject(NULL_BRUSH));
    const auto x=[&](int i){return (r.left+r.right-side)/2+MulDiv(i,side,24);};
    const auto y=[&](int i){return (r.top+r.bottom-side)/2+MulDiv(i,side,24);};
    auto path=[&](std::initializer_list<POINT> points){
        bool start=true;
        for(auto p:points){if(start)MoveToEx(dc,x(p.x),y(p.y),nullptr);else LineTo(dc,x(p.x),y(p.y));start=false;}
    };
    auto box=[&](int a,int b,int c,int d){RoundRect(dc,x(a),y(b),x(c)+1,y(d)+1,side/4,side/4);};
    auto ring=[&](int a,int b,int radius){Ellipse(dc,x(a-radius),y(b-radius),x(a+radius)+1,y(b+radius)+1);};
    switch(command)
    {
    case IdSelect:path({{4,2},{21,11},{14,13},{18,20},{15,22},{10,15},{6,20},{4,2}});break;
    case IdPanTool:
        path({{7,13},{7,6},{10,6},{10,3},{13,3},{13,5},{17,5},{17,8},{20,8},{20,16},{17,22},{9,22},{2,12},{4,10},{7,13}});
        for(int i:{10,13,17})path({{i,6},{i,12}});break;
    case IdRoot:box(2,3,22,19);path({{7,19},{7,23},{12,19}});path({{8,11},{16,11}});path({{12,7},{12,15}});break;
    case IdChild:
        box(2,2,11,8);path({{6,8},{6,17},{11,17}});
        box(11,11,23,23);path({{14,17},{20,17}});path({{17,14},{17,20}});break;
    case IdLayout:
        box(9,2,15,8);path({{12,8},{12,12}});path({{5,16},{5,12},{19,12},{19,16}});
        box(2,16,8,22);box(16,16,22,22);
        path({{12,12},{12,17}});ring(12,19,2);break;
    case IdLink:
        path({{8,11},{4,15},{3,18},{6,21},{9,21},{14,16}});
        path({{10,8},{15,3},{18,3},{21,6},{20,10},{16,13}});
        path({{8,16},{16,8}});break;
    case IdRename:path({{4,8},{4,4},{20,4},{20,8}});path({{12,4},{12,21}});path({{7,21},{17,21}});break;
    case IdImportImage:box(2,3,22,21);ring(8,9,2);path({{3,19},{9,14},{12,17},{17,11},{22,16}});break;
    case IdAlignLeft:path({{3,2},{3,22}});box(7,5,22,10);box(7,14,16,19);break;
    case IdGroup:box(6,6,18,18);for(int a:{3,17})for(int b:{3,17})box(a,b,a+4,b+4);break;
    case IdSearch:ring(10,10,7);path({{15,15},{22,22}});break;
    case IdKeys:box(1,4,23,20);for(int j:{8,12})for(int i=5;i<21;i+=4)path({{i,j},{i+1,j}});
        path({{7,16},{17,16}});break;
    case IdUndo:case IdRedo:{
        const int a=command==IdUndo?3:21,d=command==IdUndo?1:-1;
        path({{a+5*d,3},{a,8},{a+5*d,13}});path({{a,8},{a+13*d,8},{a+17*d,12},{a+17*d,20}});break;}
    case IdProperties:for(int j:{5,12,19}){const int i=j==12?16:8;
        path({{2,j},{i-2,j}});ring(i,j,2);path({{i+2,j},{22,j}});}break;
    case IdZoomIn:case IdZoomOut:path({{4,12},{20,12}});if(command==IdZoomIn)path({{12,4},{12,20}});break;
    case IdResetZoom:
        ring(7,7,3);ring(17,17,3);path({{5,20},{19,4}});break;
    case IdFit:for(int i:{-1,1})for(int j:{-1,1})path({{12+4*i,12+9*j},{12+9*i,12+9*j},{12+9*i,12+4*j}});break;
    case IdToolbarOverflow:for(int i:{5,12,19})ring(i,12,1);break;
    case IdDelete:box(6,6,18,22);path({{3,6},{21,6}});path({{9,3},{15,3}});break;
    case IdCollapse:box(3,3,21,21);path({{7,12},{17,12}});break;
    case IdCopy:case IdDuplicate:case IdPaste:box(3,3,15,15);box(9,9,21,21);break;
    case IdToggleGrid:for(int i:{4,12,20})for(int j:{4,12,20})ring(i,j,1);break;
    }
    RestoreDC(dc,saved);DeleteObject(pen);
}
