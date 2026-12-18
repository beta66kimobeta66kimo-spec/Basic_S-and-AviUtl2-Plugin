# Optional H7 cross-check from repository root. Requires an existing survival installation.
stopifnot(requireNamespace("survival", quietly=TRUE))
cat(R.version.string, "survival", as.character(packageVersion("survival")), "\n")
for (n in c(150,100000)) {
    i <- seq_len(n)-1
    d <- data.frame(time=(i*37+i%/%7)%%23+1, event=i%%4!=0,
                    x=(i*13+i%/%11)%%17-8, arm=as.numeric(i%%3!=0))
    raw <- read.csv(sprintf("docs/research/benchmarks/phase_h/h7Survival/cox-%d.csv",n),header=FALSE)
    for (method in c("efron","breslow")) {
        fit <- survival::coxph(survival::Surv(time,event) ~ x+arm, data=d, ties=method,
                               control=survival::coxph.control(eps=1e-10))
        prefix <- if(method=="efron") "coxE" else "coxB"
        compare <- function(key,estimate) {
            y <- raw$V2[raw$V1==paste0(prefix,key)]
            stopifnot(length(y)==1,is.finite(y),is.finite(estimate))
            cat(n,method,key,format(y,digits=16),format(estimate,digits=16),abs(estimate-y),"\n")
            stopifnot(abs(estimate-y)<=max(2e-8,1e-7*abs(estimate)))
        }
        compare(".partialLogLik",fit$loglik[2])
        for (j in 1:2) {
            compare(paste0(j-1,".estimate"),coef(fit)[j])
            compare(paste0(j-1,".SE"),sqrt(vcov(fit)[j,j]))
            compare(paste0(j-1,".HR"),exp(coef(fit)[j]))
        }
    }
}
