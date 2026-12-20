#pragma once
// Both sides keep the last accepted bid until the listener answers.
struct BidReview {
  int value=0;
  bool outgoing=false;
  bool begin(bool bidder,int next,int accepted,int total){
    if(value||next<=accepted||next>6*total||next>60)return false;
    value=next;outgoing=bidder;return true;
  }
  bool finish(bool fromPeer,int proposed,bool ok,int& accepted,bool& myTurn){
    if(!value||fromPeer!=outgoing||value!=proposed||myTurn!=outgoing)return false;
    if(ok){accepted=value;myTurn=!myTurn;}
    value=0;outgoing=false;return true;
  }
};
