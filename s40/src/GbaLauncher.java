import java.util.Enumeration;
import java.util.Vector;
import javax.microedition.io.Connector;
import javax.microedition.io.file.FileConnection;
import javax.microedition.io.file.FileSystemRegistry;
import javax.microedition.lcdui.Alert;
import javax.microedition.lcdui.AlertType;
import javax.microedition.lcdui.Command;
import javax.microedition.lcdui.CommandListener;
import javax.microedition.lcdui.Display;
import javax.microedition.lcdui.Displayable;
import javax.microedition.lcdui.List;
public final class GbaLauncher extends HomebrewMIDlet {
 private final Command browseCmd = new Command("Browse ROM", Command.SCREEN, 3);
 private final Command backCmd = new Command("Back", Command.BACK, 2);
 private final Command openCmd = new Command("Open", Command.OK, 1);
 private Displayable home;
 private String selectedRom = "";
 private String curDir = "";
 private final Vector entries = new Vector();
 protected String applicationName(){return "GBA-S40";}
 protected String startLabel(){return "Start GBA-S40";}
 protected String nativeResource(){return "/application.bin.parts";}
 protected boolean launchDiagnostics(){return true;}
 protected String nativeArgument(){return selectedRom;}
 protected void configureCommands(Displayable t, boolean on){home=t;if(on)t.addCommand(browseCmd);else t.removeCommand(browseCmd);}
 protected String[] instructions(int l){
  String r = selectedRom.length()>0 ? shortName(selectedRom) : "(use Browse ROM)";
  return new String[]{"GBA-S40 v0.3 / Nokia S40","Author: \u0414\u0430\u043d\u0438\u043b \u041a\u043e\u043b\u0435\u0441\u043d\u0438\u043a","Core: gpSP (Exophase/libretro)","Runtime: s40homebrew/s40","ROM: "+r,"5:A 0:B 1/3:L/R 7/9:Sel/St","#:Frameskip  *:Pause/Save","Browse ROM -> any .gba!"};}
 public void commandAction(Command c, Displayable d){if(c==browseCmd){openDir("");return;}super.commandAction(c,d);}
 private static String shortName(String p){int i=p.lastIndexOf(47);return i>=0?p.substring(i+1):p;}
 private static String rep(String s,String a,String b){StringBuffer o=new StringBuffer();int i=0,j;while((j=s.indexOf(a,i))>=0){o.append(s.substring(i,j)).append(b);i=j+a.length();}o.append(s.substring(i));return o.toString();}
 private void openDir(final String dir){
  curDir=dir; entries.removeAllElements();
  final List lst=new List(dir.length()==0?"Drives":shortName(dir.endsWith("/")?dir.substring(0,dir.length()-1):dir),List.IMPLICIT);
  try{
   if(dir.length()==0){
    Enumeration e=FileSystemRegistry.listRoots();
    while(e.hasMoreElements()){String r=(String)e.nextElement();entries.addElement(r);lst.append(r,null);}
   }else{
    FileConnection fc=(FileConnection)Connector.open("file:///"+rep(dir," ","%20"),Connector.READ);
    try{
     Vector dirs=new Vector(), files=new Vector();
     Enumeration e=fc.list();
     while(e.hasMoreElements()){String n=(String)e.nextElement();if(n.endsWith("/"))dirs.addElement(n);else if(n.toLowerCase().endsWith(".gba"))files.addElement(n);}
     for(int i=0;i<dirs.size();++i){String n=(String)dirs.elementAt(i);entries.addElement(dir+n);lst.append("[DIR] "+n,null);}
     for(int i=0;i<files.size();++i){String n=(String)files.elementAt(i);entries.addElement(dir+n);lst.append(n,null);}
    }finally{fc.close();}
   }
  }catch(Exception ex){Alert a=new Alert("GBA-S40","FS error: "+ex.getMessage(),null,AlertType.ERROR);a.setTimeout(2500);Display.getDisplay(this).setCurrent(a,home);return;}
  if(entries.size()==0)lst.append("(no .gba files)",null);
  lst.addCommand(openCmd); lst.addCommand(backCmd); lst.setSelectCommand(openCmd);
  lst.setCommandListener(new CommandListener(){
   public void commandAction(Command c,Displayable d){
    if(c==backCmd){
     if(curDir.length()==0){Display.getDisplay(GbaLauncher.this).setCurrent(home);return;}
     int p=curDir.endsWith("/")?curDir.lastIndexOf(47,curDir.length()-2):curDir.lastIndexOf(47);
     if(p<0)openDir(""); else openDir(curDir.substring(0,p+1));
    }else if((c==openCmd||c==List.SELECT_COMMAND)&&entries.size()>0){
     int idx=lst.getSelectedIndex(); if(idx<0||idx>=entries.size())return;
     String pick=(String)entries.elementAt(idx);
     if(pick.endsWith("/"))openDir(pick);
     else{selectedRom=rep(pick,"%20"," ");refreshInstructions();Display.getDisplay(GbaLauncher.this).setCurrent(home);}
    }
   }});
  Display.getDisplay(this).setCurrent(lst);
 }
}
